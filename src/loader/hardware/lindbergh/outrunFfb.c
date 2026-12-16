// OutRun 2 SP SDX Rev A's physics force feedback (outrunFfb.h). The drive board only gets what the cabinet type lets
// the game send: SDX a spring and a damper following the speed and its pages of knocks, STANDARD the pages alone, its
// cabinet's own spring doing the rest, UPLIGHT nothing. This reads the player's car instead, each tick:
// - the tyres' pull back to the straight line, heavier with the speed, and their resistance (spring, damper);
// - a drift: the spring's centre moves to the counter-steer the slide asks, and pulls harder the more it slides;
// - the road: the kerbs, the grass and the sand under each side (vibration, a pull to the side that is in it), the
//   asphalt's grain at speed;
// - the engine's shake with its revs, a knock at each gear change;
// - an impact: a kick to the side the car is thrown, a rattle, both fading;
// - the game's own pages of knocks and road (what SDX plays), on top;
// - none in the attract (its demo race included), only once a game is started;
// - outside the race: the wheel held lightly in the centre, a notch each time the menu's choice moves, a firmer knock when it
//   is taken (the game's own clicks, outrunFfbSound).
// Measured in the agent mode (Rev A, 2026-12): the fields below, the modes 0, 2, 3 (the demo race) and 4 (the
// attract), 10 and 13 (the selection) and 15 (the race).

#include "outrunFfb.h"

#include <SDL3/SDL.h>
#include <string.h>

#include "../../config/config.h"
#include "../../input/sdlInput.h"
#include "jvs.h"

#define OR2_PLAYER_CAR 0x082747dc // GetEventWork(9)'s work: the player's car (tagEVWORK_CAR)
#define OR2_MAIN_MODE 0x08303cf4  // GetCurrentMode
#define OR2_MODE_PLAYED 10 // the attract's modes are below: no force there
#define OR2_MODE_RACE 15
#define OR2_MODE_SELECT 10
#define OR2_MODE_SELECT_CAR 13

// The car's fields
#define CAR_SPEED 0x3ac    // int, km/h
#define CAR_GEAR 0x3c0     // int, 1..6
#define CAR_REVS 0x3d4     // float, tens of revolutions a minute
#define CAR_THROTTLE 0x3e4 // float, 0..1
#define CAR_SLIDE 0x172    // short, the slide's angle (65536 a turn): - while the car turns left of its path
#define CAR_CRASH 0x43b    // byte, counts down from about 30 after an impact
#define CAR_GROUND_L 0x404 // int, the ground under each side: 2 the road (SetOutFactor's bits)
#define CAR_GROUND_R 0x408

#define GROUND_KERB 0x8014     // SetOutFactor: pages 12, 13
#define GROUND_ROUGH 0x2000008 // pages 14, 15: the grass, the sand
#define GROUND_EDGE 0xc00      // the road's edge
#define GROUND_OUTSIDE (GROUND_ROUGH | GROUND_EDGE)

// Pack1's cues heard in the selection (agent mode): 4 a list's cursor, 49 the cars' carousel, 50 the courses', 52 a
// choice taken
#define CUE_CURSOR 4
#define CUE_CAROUSEL_CARS 49
#define CUE_CAROUSEL_COURSES 50
#define CUE_DECIDE 52

typedef struct
{
    bool valid;
    int mode;
    float speed; // km/h
    int gear;
    float revs; // a minute
    float throttle;
    float slide; // degrees
    int crash;
    uint32_t groundLeft;
    uint32_t groundRight;
} CarState;

static struct
{
    uint64_t lastMs;
    float slide;        // filtered, degrees
    float lastRawSlide; // the last tick's, for an impact's side
    int gear;
    int crash;
    uint64_t shiftMs; // the last gear change, 0 for none
    int shiftSign;
    uint64_t impactMs;
    float impactForce; // + to the right
    float noise;       // the rough ground's bumps, filtered
    uint32_t seed;
    int outside; // the side the car left the road by: -1 left, 1 right, 0 on the road
    int clicks;   // the menu's clicks and choices taken, as last seen
    int decides;
    uint64_t notchMs;
    int notchSign;
    bool notchDecide;
} phys;

// Counted by the game's thread, read by the effects'
static SDL_AtomicInt menuClicks;
static SDL_AtomicInt menuDecides;

void outrunFfbSound(int cue)
{
    if (cue == CUE_CURSOR || cue == CUE_CAROUSEL_CARS || cue == CUE_CAROUSEL_COURSES)
        SDL_AddAtomicInt(&menuClicks, 1);
    else if (cue == CUE_DECIDE)
        SDL_AddAtomicInt(&menuDecides, 1);
}

static int steerPlayer = -1;
static int steerAction = -1;

bool outrunFfbActive(void)
{
    const EmulatorConfig *config = getConfig();
    return config->ffbPhysics && config->crc32 == OUTRUN_2_SP_SDX_SBMB_REVA;
}

static bool guestAddress(uintptr_t address)
{
    return address >= 0x08048000 && address < 0x0a000000;
}

static CarState readCar(void)
{
    CarState car;
    memset(&car, 0, sizeof(car));
    car.mode = *(volatile int *)OR2_MAIN_MODE;
    uintptr_t work = *(volatile uint32_t *)OR2_PLAYER_CAR;
    if (!guestAddress(work))
        return car;
    const volatile uint8_t *base = (const volatile uint8_t *)work;
    car.valid = true;
    car.speed = (float)*(const volatile int *)(base + CAR_SPEED);
    car.gear = *(const volatile int *)(base + CAR_GEAR);
    car.revs = *(const volatile float *)(base + CAR_REVS) * 10.0f;
    car.throttle = *(const volatile float *)(base + CAR_THROTTLE);
    car.slide = (float)*(const volatile int16_t *)(base + CAR_SLIDE) * (360.0f / 65536.0f);
    car.crash = base[CAR_CRASH];
    car.groundLeft = *(const volatile uint32_t *)(base + CAR_GROUND_L);
    car.groundRight = *(const volatile uint32_t *)(base + CAR_GROUND_R);
    if (car.speed < 0.0f || car.speed > 600.0f || !(car.revs >= 0.0f && car.revs < 20000.0f))
        car.valid = false;
    if (!(car.throttle >= 0.0f && car.throttle <= 1.0f))
        car.throttle = 0.0f;
    return car;
}

// The steering as the game reads it, -1 (left) .. 1
static float steeringNow(void)
{
    if (steerPlayer < 0)
    {
        AgentInputKind kind;
        if (!sdlInputAgentFind("Steer", &steerPlayer, &steerAction, &kind))
        {
            steerPlayer = -1;
            return 0.0f;
        }
    }
    JVSIO *io = getJVSIO();
    if (!io || io->analogueMax <= 0)
        return 0.0f;
    float position = (float)sdlInputAgentGet(steerPlayer, steerAction) / (float)io->analogueMax;
    return SDL_clamp(position * 2.0f - 1.0f, -1.0f, 1.0f);
}

static float gain(int percent)
{
    return (float)SDL_clamp(percent, 0, 400) / 100.0f;
}

static float noiseStep(void)
{
    phys.seed = phys.seed * 1664525u + 1013904223u;
    return (float)(phys.seed >> 8) / (float)(1u << 24) * 2.0f - 1.0f;
}

// A vibration offered: the strongest of a tick is the one the wheel's sine plays
static void offerSine(OutrunFfbEffects *out, float strength, float periodMs)
{
    if (strength <= out->sineStrength || strength <= 0.0f)
        return;
    out->sineStrength = strength;
    out->sinePeriodMs = (int)SDL_clamp(periodMs, 4.0f, 1000.0f);
}

static float groundShare(uint32_t ground, uint32_t bits)
{
    return (ground & bits) ? 1.0f : 0.0f;
}

static void raceEffects(const CarState *car, uint64_t now, float dt, const OutrunFfbPage *page, OutrunFfbEffects *out,
                        float *right)
{
    const EmulatorConfig *config = getConfig();
    float steering = gain(config->ffbPhysicsSteering);
    float drift = gain(config->ffbPhysicsDrift);
    float road = gain(config->ffbPhysicsRoad);
    float engine = gain(config->ffbPhysicsEngine);
    float impacts = gain(config->ffbPhysicsImpacts);
    float speed = SDL_max(car->speed, 0.0f);
    float pace = SDL_min(speed / 160.0f, 1.0f);

    // An impact: the counter restarts, or the slide jumps. The wheel is thrown the way the car is: towards the
    // counter-steer of the new slide.
    float jump = car->slide - phys.lastRawSlide;
    bool hit = (car->crash > phys.crash + 5) || (SDL_fabsf(jump) > 25.0f && speed > 20.0f);
    if (hit && now - phys.impactMs > 250)
    {
        float side = jump < 0.0f ? 1.0f : (jump > 0.0f ? -1.0f : (phys.impactForce > 0.0f ? -1.0f : 1.0f));
        phys.impactMs = now;
        phys.impactForce = side * (0.35f + 0.5f * SDL_min(speed / 150.0f, 1.0f));
    }
    phys.crash = car->crash;
    phys.lastRawSlide = car->slide;

    // The slide, filtered (50 ms), its jumps of the impacts left out
    if (car->crash == 0)
        phys.slide += (car->slide - phys.slide) * SDL_min(dt / 0.05f, 1.0f);
    float slideSize = SDL_clamp((SDL_fabsf(phys.slide) - 4.0f) / 20.0f, 0.0f, 1.0f);

    // The tyres' pull back to the line: light when parked, heavier with the speed; the damper the other way round
    float pull = 0.10f + 0.45f * SDL_powf(pace, 0.7f);
    out->springStrength = steering * pull + drift * 0.25f * slideSize;
    out->springSaturation = SDL_clamp(out->springStrength * 1.6f, 0.0f, 1.0f);
    // A drift: the centre moves to the counter-steer, half the axis for a slide of 45 degrees. The slide is - while
    // the car turns left, which the right of the wheel catches
    if (slideSize > 0.0f)
        out->springCentre = SDL_clamp(-phys.slide / 45.0f, -1.0f, 1.0f) * 0.5f * SDL_min(drift, 2.0f);
    out->damperStrength = steering * (0.06f + 0.16f * (1.0f - pace));

    // The road under each side
    float roll = SDL_min(speed / 80.0f, 1.0f);
    float kerb = SDL_max(groundShare(car->groundLeft, GROUND_KERB), groundShare(car->groundRight, GROUND_KERB));
    float rough = SDL_max(groundShare(car->groundLeft, GROUND_ROUGH), groundShare(car->groundRight, GROUND_ROUGH));
    float edge = SDL_max(groundShare(car->groundLeft, GROUND_EDGE), groundShare(car->groundRight, GROUND_EDGE));
    bool bothKerb = (car->groundLeft & GROUND_KERB) && (car->groundRight & GROUND_KERB);
    bool bothRough = (car->groundLeft & GROUND_ROUGH) && (car->groundRight & GROUND_ROUGH);
    offerSine(out, road * roll * kerb * (bothKerb ? 0.30f : 0.22f), 33.0f);
    // Off the road at its side: 28 % under the kerbs' share of before (two steps of 15 %)
    offerSine(out, road * roll * rough * (bothRough ? 0.159f : 0.116f), 70.0f);
    offerSine(out, road * roll * edge * 0.058f, 45.0f);
    offerSine(out, road * 0.015f * pace, 25.0f);
    // The rough ground's bumps, and the pull out: off the road, the wheel drawn to the side the car left it by, both
    // wheels off or one. That side is the one that went off first, or with both at once the one the wheel turned to;
    // a kerb alone draws its own side
    phys.noise += (noiseStep() - phys.noise) * SDL_min(dt / 0.06f, 1.0f);
    *right += road * roll * rough * 0.130f * phys.noise;
    bool leftOut = car->groundLeft & GROUND_OUTSIDE, rightOut = car->groundRight & GROUND_OUTSIDE;
    if (leftOut != rightOut)
        phys.outside = rightOut ? 1 : -1;
    else if (!leftOut)
        phys.outside = 0;
    else if (!phys.outside)
        phys.outside = steeringNow() < 0.0f ? -1 : 1;
    if (phys.outside)
        *right += road * roll * 0.10f * (float)phys.outside;
    else
    {
        float leftKerb = groundShare(car->groundLeft, GROUND_KERB);
        float rightKerb = groundShare(car->groundRight, GROUND_KERB);
        *right += road * roll * 0.06f * (rightKerb - leftKerb);
    }

    // The engine: its revs shake the wheel, more on the throttle and at a standstill, the road taking over at speed
    if (car->revs > 500.0f)
    {
        float shake = engine * (0.02f + 0.03f * car->throttle) * (1.0f - 0.7f * pace);
        offerSine(out, shake, 60000.0f / car->revs);
    }
    // A gear change: a knock there and back, 80 ms
    if (car->gear != phys.gear)
    {
        if (phys.gear > 0 && car->gear > 0 && speed > 5.0f)
        {
            phys.shiftMs = now;
            phys.shiftSign = car->gear > phys.gear ? 1 : -1;
        }
        phys.gear = car->gear;
    }
    if (phys.shiftMs && now - phys.shiftMs < 100) // one smooth swing there and back, not a hard knock
        *right += engine * 0.10f * (float)phys.shiftSign * SDL_sinf((float)(now - phys.shiftMs) * 2.0f * SDL_PI_F / 100.0f);

    // The impact's kick, fading in 120 ms, and its rattle
    if (phys.impactMs && now - phys.impactMs < 500)
    {
        float age = (float)(now - phys.impactMs) / 1000.0f;
        *right += impacts * phys.impactForce * SDL_expf(-age / 0.12f);
        offerSine(out, impacts * 0.25f * SDL_expf(-age / 0.15f), 40.0f);
    }

    // The game's own pages, what the SDX cabinet plays: 12 to 15 the road's, the others its knocks
    if (page && page->playing)
    {
        float level = (float)page->level / 127.0f;
        float layer = page->page >= 12 ? road * 0.35f : impacts * 0.5f;
        *right -= level * layer; // the board's + is to the left
    }
}

// Outside the race: the wheel held in the centre; a notch each time the game clicks the menu's choice along, a knock
// back against the turn that moved it, and a firmer one when the choice is taken
static void menuEffects(const CarState *car, uint64_t now, OutrunFfbEffects *out, float *right)
{
    float menu = gain(getConfig()->ffbPhysicsMenu);
    bool select = car->mode == OR2_MODE_SELECT || car->mode == OR2_MODE_SELECT_CAR;
    out->springStrength = menu * (select ? 0.10f : 0.08f);
    out->springSaturation = SDL_clamp(out->springStrength * 1.5f, 0.0f, 1.0f);
    out->damperStrength = menu * (select ? 0.03f : 0.02f);

    int clicks = SDL_GetAtomicInt(&menuClicks), decides = SDL_GetAtomicInt(&menuDecides);
    bool click = clicks != phys.clicks, decide = decides != phys.decides;
    phys.clicks = clicks;
    phys.decides = decides;
    if (click || decide)
    {
        float position = steeringNow();
        phys.notchMs = now;
        phys.notchDecide = decide;
        // Against the turn: a wheel turned right is knocked left; at the centre, every other one each way
        phys.notchSign = position > 0.05f ? -1 : (position < -0.05f ? 1 : -phys.notchSign);
        if (phys.notchSign == 0)
            phys.notchSign = 1;
    }
    if (phys.notchMs && now - phys.notchMs < 60)
    {
        float strength = menu * (phys.notchDecide ? 0.12f : 0.08f);
        if (now - phys.notchMs < (phys.notchDecide ? 50u : 35u))
            *right += strength * (float)phys.notchSign;
        offerSine(out, strength * 0.6f, phys.notchDecide ? 25.0f : 15.0f);
    }
}

void outrunFfbEffects(uint64_t nowMs, const OutrunFfbPage *page, OutrunFfbEffects *out)
{
    memset(out, 0, sizeof(*out));
    float dt = phys.lastMs ? (float)(nowMs - phys.lastMs) / 1000.0f : 0.01f;
    dt = SDL_clamp(dt, 0.0f, 0.1f);
    phys.lastMs = nowMs;
    if (!phys.seed)
        phys.seed = 0x9e3779b9u;

    CarState car = readCar();
    float right = 0.0f;
    if (car.valid && car.mode == OR2_MODE_RACE)
    {
        // The race's own clicks are no menu's
        phys.clicks = SDL_GetAtomicInt(&menuClicks);
        phys.decides = SDL_GetAtomicInt(&menuDecides);
        raceEffects(&car, nowMs, dt, page, out, &right);
    }
    else
    {
        // Out of the race: the car's memory is not followed, its next race starts afresh
        phys.slide = 0.0f;
        phys.crash = car.crash;
        phys.lastRawSlide = car.slide;
        phys.gear = car.gear;
        phys.shiftMs = 0;
        phys.impactMs = 0;
        phys.outside = 0;
        if (car.mode >= OR2_MODE_PLAYED)
            menuEffects(&car, nowMs, out, &right);
        else
        {
            // The attract: nothing, its clicks no notch later
            phys.clicks = SDL_GetAtomicInt(&menuClicks);
            phys.decides = SDL_GetAtomicInt(&menuDecides);
        }
    }
    out->constant = SDL_clamp(-right, -1.0f, 1.0f); // + to the left
    out->springStrength = SDL_clamp(out->springStrength, 0.0f, 1.0f);
    out->damperStrength = SDL_clamp(out->damperStrength, 0.0f, 1.0f);
    out->sineStrength = SDL_clamp(out->sineStrength, 0.0f, 1.0f);
}
