// SEGA Race TV's physics force feedback (srtvFfb.h). The game's own force feedback (its drive board's torque) is kept
// as it is, and these are added from the player's car (JDM::CCarState), read each frame of a race:
// - the steering's weight: a spring growing with the speed, the tyres' resistance (a damper), lighter on the dirt;
// - a slide (the body turned away from the car's path, the game's drifts): the wheel drawn towards the counter-steer,
//   and the tyres' scrub while they squeal (the game's own tyre sound);
// - the engine: its revs shake the wheel, the rev limiter buzzes, each gear change knocks;
// - the road: the asphalt's grain at speed, the dirt rumbling, a knock when the front wheels go onto another ground,
//   the bumps (the body jolted up or down);
// - the impacts: another car touching (the game's own contact, its side from where that car is, its strength from
//   how fast they meet) and the car's path changed at once (a wall) knock the wheel towards that side and rattle it,
//   a landing thuds, a crash shakes it.
// Nothing is added while the game drives the car itself (a crash, its restart), nor in the attract's demo race (the
// game's own force is off there). Measured in the agent mode
// (2026-12): the car's fields below.

#include "srtvFfb.h"

#include <SDL3/SDL.h>
#include <string.h>

#include "../../config/config.h"
#include "../../log/log.h"
#include "../../patching/flowControl.h"

// JDM::CRaceEngine (CGameScreenCtrl::Action reads it the same way): +5 the player's car (a signed byte), +0x138 set in
// a race, +0x13c the cars' states (JDM::CCarState *, 4 bytes each)
#define ENGINE_PLAYER 0x5
#define ENGINE_RACING 0x138
#define ENGINE_STATES 0x13c

// JDM::CCarState, its fields (the setters')
#define CAR_STATUS 0x1c   // int: 2 driving; 6, 14, 16 a crash; 7, 15, 17 the restart the game drives
#define CAR_POSITION 0x24 // 3 floats, metres
#define CAR_LEFT 0x30     // 3 floats, the body's axis to its left (y up)
#define CAR_FORWARD 0x48  // 3 floats, the body's axis forwards
#define CAR_VELOCITY 0x9c // 3 floats, metres a second (setBodyV)
#define CAR_RPM 0x338     // float, about 500 idling to 6500 (the HUD's tachometer)
#define CAR_SPEED 0x340   // float, km/h (the HUD's): about 250 at the top
#define CAR_GAS 0x354     // float, 0..1 (setAccelRate)
#define CAR_SQUEAL 0x3c4  // float, the tyres' squeal (getVariableSoundValue(4)): 0, 4055 at a full slide
#define CAR_GEAR 0x3ec    // int, 1..4
#define CAR_TYRES 0x410   // 4 ints, a wheel each (GetTireFlag), the front ones first: the ground's bits
// Another car touching: for the one frame of each contact, bits (where, not the side: 2 seen from a car ahead and from
// one at the right, 8 from either side) and the other car's index (-1 none). Walls set neither
#define CAR_CONTACT 0x420
#define CAR_CONTACT_WITH 0x38c

// klib's scene manager (klGetSceneManager): +4 the scene now, 4 letters: RACE the race, ADV_ the attract (its demo
// race too), SLCT the menus
#define SCENE_NOW 0x4
#define SCENE_RACE 0x45434152u // "RACE"

#define STATUS_DRIVING 2
#define SQUEAL_FULL 4055.0f
#define FULL_SPEED 250.0f // km/h at which the speed's effects are full
// The ground's bits under a wheel: 0x102 the dirt (measured on Jake's World: 0x2000000 its asphalt, 0x800000 the
// studio's floor, 0x100 the start's)
#define GROUND_DIRT 0x102

// What the game's thread read, for the effects' thread
typedef struct
{
    bool valid;
    Uint64 sampledMs; // the race's screen gone (a menu), the samples stop: old ones are none
    float speed;      // km/h
    float rpm;
    float gas;
    float slide;  // degrees, + the body turned to the left of its path (the counter-steer to the right)
    float squeal; // 0..1
    float dirt;   // the front wheels' share on the dirt, 0..1
    // Counted, so that the effects' thread misses none between two of its ticks
    int shifts;
    int shiftSign; // + up
    int crashes;
    // Summed since the start, impulses the effects' thread takes the growth of: the knocks (+ to the right), their
    // rattle, the landings, the bumps
    double kickTotal;
    double hitTotal;
    double landTotal;
    double bumpTotal;
} Telemetry;

static SDL_SpinLock telemetryLock;
static Telemetry shared;

static const uint8_t *const *raceEngine; // JDM::CRaceEngine *
static const uint8_t *(*getSceneManager)(void);
typedef void (*ActionFn)(void *screen);
static ActionFn actionOri;

bool srtvFfbActive(void)
{
    const EmulatorConfig *config = getConfig();
    return config->cbFfbPhysics && config->crc32 == SEGA_RACE_TV_SBPF && actionOri;
}

static float gain(int percent)
{
    return (float)SDL_clamp(percent, 0, 400) / 100.0f;
}

static float dot3(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// --- the game's thread

static struct
{
    bool last; // the velocity below from the last frame
    float velocity[3];
    int status;
    int gear;
    uint32_t tyres[2]; // the front wheels' ground
    bool lastChange;   // the change below from the last frame
    float change[3];   // the velocity's change in the last frame, across (+ to the left), along and up
    int quiet;         // frames left after an impact, its rebound not another
    float lastImpact;  // that impact's strength
} game;

// Another car's state, by its index (the contact's)
static const uint8_t *carState(int index)
{
    const uint8_t *engine = *raceEngine;
    if (!engine || index < 0 || index >= 8 || index == (int8_t)engine[ENGINE_PLAYER])
        return NULL;
    return *(const uint8_t *const *)(engine + ENGINE_STATES + index * 4);
}

// An impact, strength 0..1, right + towards the right: a knock and its rattle. Within the frames after one (its
// rebound, the contact's next frames) only what is stronger adds
static void impact(Telemetry *t, float strength, float right)
{
    if (game.quiet > 0)
    {
        if (strength <= game.lastImpact)
            return;
        float more = strength - game.lastImpact;
        game.lastImpact = strength;
        strength = more;
    }
    else
        game.lastImpact = strength;
    game.quiet = 8;
    t->hitTotal += strength;
    t->kickTotal += strength * right;
}

// The player's car in a race, none in the attract's demo race
static const uint8_t *playerCar(void)
{
    const uint8_t *scenes = getSceneManager();
    if (!scenes || *(const uint32_t *)(scenes + SCENE_NOW) != SCENE_RACE)
        return NULL;
    const uint8_t *engine = *raceEngine;
    if (!engine || !*(const uint32_t *)(engine + ENGINE_RACING))
        return NULL;
    int player = (int8_t)engine[ENGINE_PLAYER];
    if (player < 0 || player >= 8)
        return NULL;
    return *(const uint8_t *const *)(engine + ENGINE_STATES + player * 4);
}

static void sample(void)
{
    const uint8_t *car = playerCar();
    SDL_LockSpinlock(&telemetryLock);
    Telemetry t = shared;
    SDL_UnlockSpinlock(&telemetryLock);
    t.sampledMs = SDL_GetTicks();
    int status = car ? *(const int *)(car + CAR_STATUS) : 0;
    // A crash: the game takes the car over
    if (game.status == STATUS_DRIVING && status != STATUS_DRIVING && car)
        t.crashes++;
    game.status = status;
    t.valid = car && status == STATUS_DRIVING;
    if (!t.valid)
    {
        game.last = false;
        game.gear = 0;
        game.tyres[0] = game.tyres[1] = 0;
        game.lastChange = false;
        game.quiet = 0;
    }
    else
    {
        const float *velocity = (const float *)(car + CAR_VELOCITY);
        const float *left = (const float *)(car + CAR_LEFT);
        const float *forward = (const float *)(car + CAR_FORWARD);
        t.speed = *(const float *)(car + CAR_SPEED);
        t.rpm = *(const float *)(car + CAR_RPM);
        t.gas = SDL_clamp(*(const float *)(car + CAR_GAS), 0.0f, 1.0f);
        t.squeal = SDL_clamp(*(const float *)(car + CAR_SQUEAL) / SQUEAL_FULL, 0.0f, 1.0f);
        if (!(t.speed >= 0.0f && t.speed < 1000.0f))
            t.speed = 0.0f;
        if (!(t.rpm >= 0.0f && t.rpm < 20000.0f))
            t.rpm = 0.0f;

        // The slide: the path's angle to the body (measured: below 1.5 degrees straight on, 3 to 8 in a turn, 15 to 45
        // in a slide, the tyres squealing)
        float across = dot3(velocity, left), along = dot3(velocity, forward);
        t.slide = t.speed > 30.0f ? -SDL_atan2f(across, SDL_fabsf(along)) * 180.0f / SDL_PI_F : 0.0f;
        if (!(t.slide > -90.0f && t.slide < 90.0f))
            t.slide = 0.0f;

        // A gear change while driving
        int gear = *(const int *)(car + CAR_GEAR);
        if (gear != game.gear)
        {
            if (game.gear > 0 && gear > 0 && t.speed > 20.0f)
            {
                t.shifts++;
                t.shiftSign = gear > game.gear ? 1 : -1;
            }
            game.gear = gear;
        }

        // The velocity's change in a frame, in the body's axes (measured, per frame: 99 % of the frames below 3.3 m/s
        // across and 0.8 up; a wall or a car 3 to 35, a landing 2 to 15 up)
        if (game.quiet > 0)
            game.quiet--;
        const int *contactWith = (const int *)(car + CAR_CONTACT_WITH);
        bool contact = *(const int *)(car + CAR_CONTACT) != 0;
        if (game.last)
        {
            float change[3];
            for (int i = 0; i < 3; i++)
                change[i] = velocity[i] - game.velocity[i];
            float sideways = dot3(change, left), lengthways = dot3(change, forward);
            float flat = SDL_sqrtf(sideways * sideways + lengthways * lengthways);
            // How much it changed from the last frame's change: a hit's is sudden (measured: half the frames below
            // 0.01, 90 % below 0.3; a wall 2.5 to 60, a car 3 to 9, its rebound the next frame)
            float jerk = game.lastChange ? SDL_sqrtf((sideways - game.change[0]) * (sideways - game.change[0]) +
                                                     (lengthways - game.change[1]) * (lengthways - game.change[1]))
                                         : 0.0f;
            if (contact)
            {
                // Another car: its side from where it is, its strength from how fast they meet (felt even when soft);
                // one ahead or behind mostly a jolt
                const uint8_t *other = carState(*contactWith);
                float right = flat > 0.5f ? sideways / flat : 0.0f, meet = flat;
                if (other)
                {
                    float d[3], rel[3];
                    const float *position = (const float *)(car + CAR_POSITION);
                    for (int i = 0; i < 3; i++)
                    {
                        d[i] = ((const float *)(other + CAR_POSITION))[i] - position[i];
                        rel[i] = ((const float *)(other + CAR_VELOCITY))[i] - velocity[i];
                    }
                    float distance = SDL_sqrtf(dot3(d, d));
                    if (distance > 0.1f && distance < 12.0f)
                    {
                        float across = dot3(d, left), ahead = dot3(d, forward);
                        right = (across > 0.0f ? -1.0f : 1.0f) * SDL_clamp(SDL_fabsf(across) / 1.5f, 0.3f, 1.0f);
                        if (SDL_fabsf(ahead) > 2.0f * SDL_fabsf(across))
                            right *= 0.4f;
                        meet = SDL_max(meet, -dot3(rel, d) / distance);
                    }
                }
                impact(&t, 0.45f + 0.55f * SDL_clamp(meet / 8.0f, 0.0f, 1.0f), right);
            }
            else if (jerk > 2.5f && flat > 1.5f && flat < 100.0f)
            {
                // A wall: pushed to the left, the hit came from the right, the wheel knocked to the right
                impact(&t, SDL_clamp(0.3f + (flat - 1.5f) / 12.0f, 0.0f, 1.0f), sideways / flat);
            }
            // A bump's is sudden too: a fall changes the vertical speed by as much every frame
            float up = change[1];
            float bump = game.lastChange ? SDL_min(SDL_fabsf(up), SDL_fabsf(up - game.change[2])) : 0.0f;
            game.change[0] = sideways;
            game.change[1] = lengthways;
            game.change[2] = up;
            game.lastChange = true;
            if (up > 2.0f && up < 100.0f)
                t.landTotal += SDL_min((up - 2.0f) / 10.0f, 1.0f);
            else if (bump > 0.4f && SDL_fabsf(up) <= 2.0f)
                t.bumpTotal += bump - 0.4f;
        }
        memcpy(game.velocity, velocity, sizeof(game.velocity));
        game.last = true;

        // The front wheels' ground: the dirt, and a knock to the side of the wheel going onto another ground
        float dirt = 0.0f;
        for (int w = 0; w < 2; w++)
        {
            uint32_t tyre = *(const uint32_t *)(car + CAR_TYRES + w * 4);
            dirt += (tyre & GROUND_DIRT) == GROUND_DIRT ? 0.5f : 0.0f;
            if (tyre && game.tyres[w] && tyre != game.tyres[w] && t.speed > 20.0f)
            {
                t.kickTotal += (w == 0 ? -1.0f : 1.0f) * 0.05f;
                t.bumpTotal += 0.1f;
            }
            game.tyres[w] = tyre;
        }
        t.dirt = dirt;
    }
    SDL_LockSpinlock(&telemetryLock);
    shared = t;
    SDL_UnlockSpinlock(&telemetryLock);
}

// Each frame of a race, the race's screen updated: the car read first. Not with the option off: nobody takes the totals
// then, and they would all come at once when it is switched on
static void actionHook(void *screen)
{
    if (srtvFfbActive())
        sample();
    else
        memset(&game, 0, sizeof(game)); // all read anew at the next start
    actionOri(screen);
}

void srtvFfbInstall(void)
{
    // CGameScreenCtrl::Action: push edi, esi, ebp, ebx; sub esp, 0x28 (7 bytes); mov edi, [esp + 0x3c];
    // mov ebx, [CRaceEngine *]
    uint8_t *action = (uint8_t *)findStaticFnAddr("_ZN15CGameScreenCtrl6ActionEv");
    if (!action || action[0] != 0x57 || action[4] != 0x83 || action[5] != 0xec || action[0xb] != 0x8b ||
        action[0xc] != 0x1d)
    {
        log_warn("SEGA Race TV: the race's screen not as expected, no physics force feedback");
        return;
    }
    *(void **)&getSceneManager = findStaticFnAddr("_ZN4klib17klGetSceneManagerEv");
    if (!getSceneManager)
    {
        log_warn("SEGA Race TV: the scene manager not found, no physics force feedback");
        return;
    }
    raceEngine = (const uint8_t *const *)(uintptr_t)*(const uint32_t *)(action + 0xd);
    actionOri = (ActionFn)trampolineHook(action, (void *)actionHook, 7);
    if (!actionOri)
        log_warn("SEGA Race TV: the race's screen not hooked, no physics force feedback");
}

// --- the effects' thread

static struct
{
    Uint64 lastMs;
    uint32_t seed;
    float noise;
    float slideSmooth; // degrees
    float weightSmooth;
    int shifts, crashes;
    Uint64 shiftMs;
    int shiftSign;
    Uint64 crashMs;
    double kickTotal, hitTotal, landTotal, bumpTotal; // the totals already taken
    float kick; // the knock now, + to the right, fading
    float hit;  // its rattle, fading
    float land; // a landing's thud, fading
    float bump; // the bumps' shake, fading
} fx;

static float noiseStep(void)
{
    fx.seed = fx.seed * 1664525u + 1013904223u;
    return (float)(fx.seed >> 8) / (float)(1u << 24) * 2.0f - 1.0f;
}

// A vibration offered: the strongest of a tick is the one the wheel's sine plays
static void offerSine(SrtvFfbEffects *out, float strength, float periodMs)
{
    if (strength <= out->sineStrength || strength <= 0.0f)
        return;
    out->sineStrength = strength;
    out->sinePeriodMs = (int)SDL_clamp(periodMs, 4.0f, 1000.0f);
}

void srtvFfbEffects(uint64_t nowMs, SrtvFfbEffects *out)
{
    memset(out, 0, sizeof(*out));
    bool resumed = nowMs - fx.lastMs > 250; // switched on again, or after a pause: what is left from before is old
    float dt = fx.lastMs ? SDL_clamp((float)(nowMs - fx.lastMs) / 1000.0f, 0.0f, 0.1f) : 0.01f;
    fx.lastMs = nowMs;
    if (!fx.seed)
        fx.seed = 0x9e3779b9u;

    SDL_LockSpinlock(&telemetryLock);
    Telemetry t = shared;
    SDL_UnlockSpinlock(&telemetryLock);
    const EmulatorConfig *config = getConfig();
    float impacts = gain(config->cbFfbImpacts);

    // A crash: a heavy rattle, fading over 600 ms, while the game takes the car over
    if (resumed || t.crashes != fx.crashes)
    {
        fx.crashes = t.crashes;
        fx.crashMs = resumed ? 0 : nowMs;
    }
    if (fx.crashMs && nowMs - fx.crashMs < 600)
        offerSine(out, impacts * 0.35f * SDL_expf(-(float)(nowMs - fx.crashMs) / 200.0f), 28.0f);

    // a sample taken after nowMs was read is a fresh one
    if (!t.valid || resumed || (nowMs > t.sampledMs && nowMs - t.sampledMs > 250))
    {
        // Out of a race or the game driving: nothing more, the events since then not played at the next one
        fx.shifts = t.shifts;
        fx.kickTotal = t.kickTotal;
        fx.hitTotal = t.hitTotal;
        fx.landTotal = t.landTotal;
        fx.bumpTotal = t.bumpTotal;
        fx.shiftMs = 0;
        fx.slideSmooth = 0.0f;
        fx.weightSmooth = 0.0f;
        fx.kick = fx.hit = fx.land = fx.bump = 0.0f;
        out->sineStrength = SDL_clamp(out->sineStrength, 0.0f, 1.0f);
        return;
    }

    float steering = gain(config->cbFfbSteering);
    float drift = gain(config->cbFfbDrift);
    float road = gain(config->cbFfbRoad);
    float engine = gain(config->cbFfbEngine);
    float kerbs = gain(config->cbFfbKerbs);
    float pace = SDL_clamp(t.speed / FULL_SPEED, 0.0f, 1.0f);
    float right = 0.0f; // the constant, + to the right

    // The steering's weight: light when slow, heavier with the speed, lighter on the dirt; eased over 150 ms
    float weight = (0.04f + 0.22f * SDL_powf(pace, 0.8f)) * (1.0f - 0.3f * t.dirt);
    fx.weightSmooth += (weight - fx.weightSmooth) * SDL_min(dt / 0.15f, 1.0f);
    out->springStrength = steering * fx.weightSmooth;
    out->damperStrength = steering * (0.04f + 0.05f * pace);

    // A slide: the wheel drawn towards the counter-steer, from 4 degrees of the body's turn, full at 24; the spring's
    // centre moved there; the tyres' scrub while they squeal
    fx.slideSmooth += (t.slide - fx.slideSmooth) * SDL_min(dt / 0.06f, 1.0f);
    float slide = SDL_clamp((SDL_fabsf(fx.slideSmooth) - 4.0f) / 20.0f, 0.0f, 1.0f);
    if (slide > 0.0f && drift > 0.0f)
    {
        float counter = fx.slideSmooth > 0.0f ? 1.0f : -1.0f;
        out->springStrength += drift * 0.12f * slide;
        out->springCentre = counter * SDL_min(drift, 2.0f) * 0.35f * slide;
        right += counter * drift * 0.10f * slide;
    }
    offerSine(out, drift * 0.06f * t.squeal * SDL_max(pace, 0.3f), 30.0f);
    out->springSaturation = SDL_clamp(out->springStrength * 1.6f, 0.0f, 1.0f);

    // The road: the asphalt's grain at speed; the dirt rumbling and its bumps pulling the wheel about
    float roll = SDL_min(t.speed / 100.0f, 1.0f);
    offerSine(out, road * 0.014f * pace, 22.0f);
    offerSine(out, road * roll * t.dirt * 0.12f, 40.0f);
    fx.noise += (noiseStep() - fx.noise) * SDL_min(dt / 0.05f, 1.0f);
    right += road * roll * t.dirt * 0.10f * fx.noise;

    // The bumps and the ground's changes: their shake, fading within some 120 ms
    float bump = (float)(t.bumpTotal - fx.bumpTotal);
    fx.bumpTotal = t.bumpTotal;
    fx.bump = SDL_clamp(fx.bump * SDL_expf(-dt / 0.12f) + bump * 0.5f, 0.0f, 0.6f);
    offerSine(out, kerbs * fx.bump, 35.0f);

    // The engine: its revs shake the wheel, more on the throttle and slow, the road taking over at speed, at 12 Hz
    // idling to 50 Hz at the top; the rev limiter buzzes
    if (t.rpm > 400.0f)
    {
        float revs = SDL_clamp((t.rpm - 500.0f) / 6000.0f, 0.0f, 1.0f);
        float shake = engine * (0.010f + 0.020f * revs + 0.015f * t.gas) * (1.0f - 0.6f * pace);
        offerSine(out, shake, 1000.0f / (12.0f + 38.0f * revs));
        if (t.rpm > 6400.0f && t.gas > 0.5f)
            offerSine(out, engine * 0.05f * SDL_min((t.rpm - 6400.0f) / 300.0f, 1.0f), 20.0f);
    }
    // A gear change: one smooth swing there and back, 90 ms
    if (t.shifts != fx.shifts)
    {
        fx.shifts = t.shifts;
        fx.shiftMs = nowMs;
        fx.shiftSign = t.shiftSign;
    }
    if (fx.shiftMs && nowMs - fx.shiftMs < 90)
        right += engine * 0.06f * (float)fx.shiftSign * SDL_sinf((float)(nowMs - fx.shiftMs) * 2.0f * SDL_PI_F / 90.0f);

    // The impacts: a knock towards their side (fading within 100 ms) and a rattle (180 ms); a landing's thud, the
    // wheel heavier for a moment (150 ms)
    float kick = (float)(t.kickTotal - fx.kickTotal), hit = (float)(t.hitTotal - fx.hitTotal);
    float land = (float)(t.landTotal - fx.landTotal);
    fx.kickTotal = t.kickTotal;
    fx.hitTotal = t.hitTotal;
    fx.landTotal = t.landTotal;
    fx.kick = SDL_clamp(fx.kick * SDL_expf(-dt / 0.10f) + kick * 0.8f, -0.9f, 0.9f);
    fx.hit = SDL_clamp(fx.hit * SDL_expf(-dt / 0.18f) + hit * 0.5f, 0.0f, 0.6f);
    fx.land = SDL_clamp(fx.land * SDL_expf(-dt / 0.15f) + land * 0.5f, 0.0f, 0.5f);
    right += impacts * fx.kick;
    offerSine(out, impacts * fx.hit, 30.0f);
    offerSine(out, impacts * fx.land, 55.0f);
    out->springStrength *= 1.0f + impacts * fx.land;

    out->constant = SDL_clamp(-right, -1.0f, 1.0f); // + to the left
    out->springStrength = SDL_clamp(out->springStrength, 0.0f, 1.0f);
    out->springCentre = SDL_clamp(out->springCentre, -1.0f, 1.0f);
    out->damperStrength = SDL_clamp(out->damperStrength, 0.0f, 1.0f);
    out->sineStrength = SDL_clamp(out->sineStrength, 0.0f, 1.0f);
}
