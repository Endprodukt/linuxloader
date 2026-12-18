// Cruis'n Blast's physics force feedback (cruisnBlastFfb.h). The game's own force feedback (UpdateWheel, its
// g_ffwheel) is a centring of fixed stiffness, whatever the speed, and the knocks of the walls, the other cars, the
// landings and the nitro: it is kept as it is, and these are added from the player's car, read each frame:
// - the steering's weight: a spring growing with the speed, the tyres' resistance (a damper), lighter on loose ground;
// - a drift (the body turned into the turn): the wheel drawn towards the counter-steer, and the tyres' scrub;
// - the engine: its revs shake the wheel (more on the throttle; revved on the start line, it rocks it), the rev
//   limiter buzzes, each gear change knocks; the boost (the nitro) sways it slowly from side to side, to be held
//   straight;
// - the ground under each wheel, the front ones the most: the asphalt's grain at speed, other hard ground coarser, the
//   dirt and the grass rumbling and pulling to the side that is in them, the water dragging, the wet road lighter, a
//   knock when a front wheel goes onto another ground, the road's slope across the car pulling downhill;
// - the kerbs, the pavement's edges and the bumps: each wheel's own jolt, the car's physics points pushed up apart
//   from the body; a front wheel's jerks the steering to its side, a rear wheel's shakes it (the hop of a drift's
//   start softened);
// - the road's waves: the whole body pushed up (a dip, the foot of a rise) makes the steering heavier with a thud,
//   lifted (a crest) lighter;
// - the walls: a rattle on each hit, a scrape while the car slides along one (the game's own knock stays);
// - the objects knocked over (signs, cones, bins, glass), which the game gives no force: a knock from their side.
// Nothing is added in the air, nor at the landing: the flights stay the game's own.
// Measured in the agent mode (1.25, 2026-12): the car's fields below.

#include "cruisnBlastFfb.h"

#include <SDL3/SDL.h>
#include <string.h>

#include "../../config/config.h"
#include "../../log/log.h"
#include "../../patching/flowControl.h"

// The player's car (RTCar), its fields
#define CAR_SIDE 0x2ac     // 3 floats, the body's axis to its left
#define CAR_FORWARD 0x2b8  // 3 floats, the body's axis forwards
#define CAR_POSITION 0x2c4 // 3 floats
#define CAR_STEER 0x2e8    // float, -1 (left) .. 1, as the game reads the wheel
#define CAR_GAS 0x2ec      // float, 0..1
#define CAR_GEAR 0x304     // int, 1.., 0 on the start line
#define CAR_RPM 0x308      // float, 500 .. about 7800 (the HUD's 500 .. 7700)
#define CAR_DRIFT 0x328    // float, RTCarDrift::val: -1 .. 1, - into a turn to the left; the body turned by 28.8 degrees
#define CAR_DRIFT_ROT 0x34c // float, degrees more (RTCar::GetDriftRot: -val * pi / 6.25 + this, in radians)
#define CAR_FLAGS 0x3d8    // int: 1 in the air (RTCar::IsInAir), 2 on the ground (IsOnGround)
#define CAR_WHEEL_CONTACT 0x468 // 4 ints, a wheel each: 2 touching the ground (RTCar::GroundCollision)
#define CAR_WHEEL_NORMAL 0x478  // 4 x 3 floats, a wheel each: the ground's normal under it (y up)
#define CAR_WHEEL_GROUND 0x4a8  // 4 ints, a wheel each: the ground's kind (SpawnWheelEffect's table, EdgeCollision)
#define CAR_PARTICLES 0x4dc     // the physics' points: +4 their positions, +8 the last step's (3 floats each)
#define CAR_SPEED 0x4e0         // float, RTCar::Speed: about 45 to 75 in a race
#define CAR_WALLS 0x5a0         // 8 ints, RTCar::HasHitWallRecently's: about 485 at a contact, counting down

#define FLAG_AIR 1

// The wheels, the physics' first 4 points (GroundCollision): 0 front left, 1 front right, 2 rear left, 3 rear right;
// points 4 to 7 the body's
#define WHEEL_FRONT(w) ((w) < 2)
#define WHEEL_LEFT(w) ((w) == 0 || (w) == 2)
#define POINTS 8

// The grounds: 0 the asphalt (the only one with skid marks, UpdateSkid), 5 to 9 SpawnWheelEffect's, 13 an edge
// (EdgeCollision levels the car on it); the others some other hard ground
#define GROUND_ASPHALT 0
#define GROUND_DIRT 5
#define GROUND_WATER 6
#define GROUND_SHALLOW 7
#define GROUND_WET 8
#define GROUND_GRASS 9
#define GROUND_EDGE 13

#define FULL_SPEED 70.0f // Speed() at which the speed's effects are full

// The ground's kinds a wheel can change between
enum
{
    KIND_HARD,
    KIND_LOOSE,
    KIND_WATER,
    KIND_EDGE,
};

// What the game's thread read, for the effects' thread
typedef struct
{
    bool valid;
    float speed;
    float rpm;
    float gas;
    float steer;
    float slide; // degrees, + the game's drift turning the body to the left of its path (the counter-steer to the right)
    bool air;
    bool boost; // the nitro burning (IsPlayerNitroActive)
    // Counted, so that the effects' thread misses none between two of its ticks
    int shifts;
    int shiftSign; // + up
    int wallHits;
    bool scraping;
    // Summed since the start: the wheels' knocks (+ to the right) and their shake, as impulses the effects' thread
    // takes the growth of
    double kickTotal;
    double joltTotal;
    double heaveTotal; // the body's upward pushes, + up (a dip), - a crest
    // The ground under each side, shares weighted to the front wheels, 0..1: [0] left, [1] right
    float dirt[2], grass[2], water[2], wet[2], hard[2], edge[2];
    float frontLoose; // the front wheels' share on dirt or grass, 0..1
    float frontWater;
    float slope; // the ground's slope across the car under the front wheels, + down to the left
    bool touching;
} Telemetry;

// The objects knocked over, from the game's hooks (any thread)
typedef struct
{
    double total; // their knocks' strengths, summed
    double kick;  // the same, + to the right
    // The object being knocked over: its parts sent flying within 40 ms, their sides averaged
    Uint64 lastMs;
    float lastStrength;
    float sideSum;
    int parts;
} Objects;

static SDL_SpinLock telemetryLock;
static Telemetry shared;
static Objects objects;

static void *(*getPlayerCar)(void);
static bool (*isPlayerNitroActive)(void);
static void (*sendFlyingDefault)(void *flyer, void *car);
static void (*sendFlyingKnockdown)(void *flyer, void *car);
static void (*glassShatter)(void *group, float *position, float *direction, void *car);

bool cruisnBlastFfbActive(void)
{
    const EmulatorConfig *config = getConfig();
    return config->cbFfbPhysics && config->crc32 == CRUISN_BLAST && getPlayerCar;
}

static float gain(int percent)
{
    return (float)SDL_clamp(percent, 0, 400) / 100.0f;
}

float cruisnBlastFfbMenuScale(void)
{
    if (!cruisnBlastFfbActive())
        return 0.25f;
    return SDL_min(0.6f * gain(getConfig()->cbFfbMenu), 1.0f);
}

static float dot3(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// --- the objects knocked over

// An object at position hit by car: if it is the player's, a knock by the speed, from the object's side, more from
// the front than the back. The elements of one object sent flying in one frame make one knock
static void objectHit(const float *position, void *car, float size)
{
    if (!car || !cruisnBlastFfbActive() || car != getPlayerCar())
        return;
    const uint8_t *c = (const uint8_t *)car;
    float speed = *(const float *)(c + CAR_SPEED);
    if (!(speed >= 0.0f && speed < 500.0f))
        speed = 0.0f;
    float strength = size * (0.3f + 0.7f * SDL_clamp(speed / FULL_SPEED, 0.0f, 1.0f));
    float right = 0.0f;
    if (position)
    {
        float d[3];
        for (int i = 0; i < 3; i++)
            d[i] = position[i] - ((const float *)(c + CAR_POSITION))[i];
        float left = dot3(d, (const float *)(c + CAR_SIDE));
        float ahead = dot3(d, (const float *)(c + CAR_FORWARD));
        if (SDL_fabsf(left) < 20.0f && SDL_fabsf(ahead) < 20.0f) // a position that makes sense
            right = (left > 0.0f ? -1.0f : 1.0f) * SDL_clamp(SDL_fabsf(left) / 0.9f, 0.0f, 1.0f) *
                    (ahead > 0.0f ? 1.0f : 0.3f);
    }
    Uint64 now = SDL_GetTicks();
    SDL_LockSpinlock(&telemetryLock);
    if (now - objects.lastMs < 40)
    {
        // Another part of the same object: its knock taken again with the side of all its parts so far, and only
        // the strength above the one already given
        float before = objects.lastStrength * objects.sideSum / (float)objects.parts;
        objects.parts++;
        objects.sideSum += right;
        if (strength > objects.lastStrength)
        {
            objects.total += strength - objects.lastStrength;
            objects.lastStrength = strength;
        }
        objects.kick += objects.lastStrength * objects.sideSum / (float)objects.parts - before;
    }
    else
    {
        objects.total += strength;
        objects.kick += strength * right;
        objects.lastStrength = strength;
        objects.sideSum = right;
        objects.parts = 1;
    }
    objects.lastMs = now;
    SDL_UnlockSpinlock(&telemetryLock);
}

// FlyerElements: +0x5c its position (SendFlyingDefault)
static void sendFlyingDefaultHook(void *flyer, void *car)
{
    objectHit(flyer ? (const float *)((const uint8_t *)flyer + 0x5c) : NULL, car, 1.0f);
    sendFlyingDefault(flyer, car);
}

static void sendFlyingKnockdownHook(void *flyer, void *car)
{
    objectHit(flyer ? (const float *)((const uint8_t *)flyer + 0x5c) : NULL, car, 1.0f);
    sendFlyingKnockdown(flyer, car);
}

static void glassShatterHook(void *group, float *position, float *direction, void *car)
{
    objectHit(position, car, 0.7f);
    glassShatter(group, position, direction, car);
}

// The game's function at name hooked, its own then run after replacement's reading (saveSize: the whole instructions
// its jump overwrites, for the Linux trampoline)
static void *hookAfter(const char *name, void *replacement, size_t saveSize)
{
    void *address = findStaticFnAddr(name);
    void *original = address ? trampolineHook(address, replacement, saveSize) : NULL;
    if (!original)
        log_warn("Cruis'n Blast: %s not hooked, no force from the objects it throws", name);
    return original;
}

void cruisnBlastFfbInstall(void)
{
    *(void **)&getPlayerCar = findStaticFnAddr("GetPlayerCar");
    if (!getPlayerCar)
    {
        log_warn("Cruis'n Blast: GetPlayerCar not found, no physics force feedback");
        return;
    }
    *(void **)&isPlayerNitroActive = findStaticFnAddr("IsPlayerNitroActive");
    if (!isPlayerNitroActive)
        log_warn("Cruis'n Blast: IsPlayerNitroActive not found, no shake of the boost");
    // The objects the cars throw (RaceFlyer_Update): only one of its five ways gives the game's own knock (FlyerCollFF)
    // push ebp, edi, esi, ebx; sub esp, imm8 (7 bytes) / imm32 (10)
    *(void **)&sendFlyingDefault =
        hookAfter("_Z17SendFlyingDefaultP13FlyerElementsP5RTCar", (void *)sendFlyingDefaultHook, 7);
    *(void **)&sendFlyingKnockdown =
        hookAfter("_Z19SendFlyingKnockdownP13FlyerElementsP5RTCar", (void *)sendFlyingKnockdownHook, 7);
    *(void **)&glassShatter =
        hookAfter("_Z23GlassFlyerGroup_ShatterP10FlyerGroupPfS1_P5RTCar", (void *)glassShatterHook, 10);
}

// --- the game's thread

static int groundKind(int ground)
{
    if (ground == GROUND_DIRT || ground == GROUND_GRASS)
        return KIND_LOOSE;
    if (ground == GROUND_WATER || ground == GROUND_SHALLOW)
        return KIND_WATER;
    if (ground == GROUND_EDGE)
        return KIND_EDGE;
    return KIND_HARD;
}

static struct
{
    bool flying;
    Uint64 landedMs;
    int gear;
    int wallMax;
    int scrapeFrames;
    bool points; // lastRise valid
    float lastRise[4]; // each wheel's rise in the last step, apart from the body's
    int lastKind[2];   // the front wheels' ground, -1 off the ground
    float lastBody;    // the body's rise in the last step
    float drift;       // the drift's value the last frame
    Uint64 driftMs;    // when it last moved fast: a drift's start, its hop
} game = {.lastKind = {-1, -1}};

// The wheels' jolts: each wheel's rise in the physics' last step, apart from the body's, changed since the last frame;
// what the four share (the whole car landing or rising) taken off. A front wheel's knocks the steering to its side
// (a kerb taken by the right front wheel pushes it back, turning the wheel right), a dropping wheel a little
static void wheelJolts(const uint8_t *car, Uint64 now, Telemetry *t)
{
    const uint8_t *physics = *(const uint8_t *const *)(car + CAR_PARTICLES);
    const float *position = physics ? *(const float *const *)(physics + 4) : NULL;
    const float *last = physics ? *(const float *const *)(physics + 8) : NULL;
    if (!position || !last || t->air)
    {
        game.points = false;
        return;
    }
    float rise[POINTS];
    for (int p = 0; p < POINTS; p++)
        rise[p] = position[p * 3 + 1] - last[p * 3 + 1];
    float body = (rise[4] + rise[5] + rise[6] + rise[7]) * 0.25f;
    float bodyJolt = game.points ? body - game.lastBody : 0.0f; // the body's push, + up
    game.lastBody = body;
    float jolt[4], shared4 = 0.0f;
    for (int w = 0; w < 4; w++)
    {
        float wheelRise = rise[w] - body;
        jolt[w] = game.points ? wheelRise - game.lastRise[w] : 0.0f;
        game.lastRise[w] = wheelRise;
        shared4 += jolt[w] * 0.25f;
    }
    bool settled = game.points && now - game.landedMs > 150; // the landing's own shake is the game's
    game.points = true;
    if (!settled)
        return;
    // The road's waves: the body pushed up or let down as a whole, above 0.002 a step (measured: half of the frames
    // 0, one in ten above 0.0025 on the first track's smooth road)
    if (bodyJolt > 0.002f && bodyJolt < 1.0f)
        t->heaveTotal += bodyJolt - 0.002f;
    else if (bodyJolt < -0.002f && bodyJolt > -1.0f)
        t->heaveTotal += bodyJolt + 0.002f;
    // A drift's start makes the car hop (measured: 0.1 to 0.14 at single wheels): a third of it
    float hop = now - game.driftMs < 300 ? 0.35f : 1.0f;
    for (int w = 0; w < 4; w++)
    {
        float j = (jolt[w] - shared4) * hop;
        if (!(j > -2.0f && j < 2.0f))
            continue;
        // Below 0.015 the road's own small movements (measured: about 0.015 on London's smooth asphalt)
        float impulse = j > 0.015f ? j - 0.015f : (j < -0.015f ? (j + 0.015f) * 0.4f : 0.0f);
        if (impulse == 0.0f)
            continue;
        if (WHEEL_FRONT(w))
            t->kickTotal += (WHEEL_LEFT(w) ? -1.0f : 1.0f) * SDL_fabsf(impulse) * (impulse > 0.0f ? 2.0f : 0.8f);
        t->joltTotal += SDL_fabsf(impulse) * (WHEEL_FRONT(w) ? 1.0f : 0.6f);
    }
}

void cruisnBlastFfbSample(bool inRace)
{
    if (!cruisnBlastFfbActive())
        return;
    Uint64 now = SDL_GetTicks();
    const uint8_t *car = inRace ? (const uint8_t *)getPlayerCar() : NULL;

    SDL_LockSpinlock(&telemetryLock);
    Telemetry t = shared;
    SDL_UnlockSpinlock(&telemetryLock);
    t.valid = car != NULL;
    if (!car)
    {
        t.air = false;
        t.boost = false;
        t.scraping = false;
        t.touching = false;
        game.flying = false;
        game.gear = 0;
        game.wallMax = 0;
        game.scrapeFrames = 0;
        game.points = false;
        game.lastKind[0] = game.lastKind[1] = -1;
    }
    else
    {
        t.speed = *(const float *)(car + CAR_SPEED);
        t.rpm = *(const float *)(car + CAR_RPM);
        t.gas = SDL_clamp(*(const float *)(car + CAR_GAS), 0.0f, 1.0f);
        t.steer = SDL_clamp(*(const float *)(car + CAR_STEER), -1.0f, 1.0f);
        // The drift (pumping the gas in a turn, RTCar::PedalCheck): the body turned into the turn, as
        // RTCar::GetDriftRot turns it. The car's path itself follows the steering (the arcade's grip): no slide of its
        // own to feel (measured: its body lags the path at each turn-in, which would draw the wheel into the turn)
        float rot = *(const float *)(car + CAR_DRIFT_ROT);
        float driftValue = SDL_clamp(*(const float *)(car + CAR_DRIFT), -1.0f, 1.0f);
        if (SDL_fabsf(driftValue - game.drift) > 0.02f) // a drift starting (pumping the gas): about 0.05 a frame
            game.driftMs = now;
        game.drift = driftValue;
        t.slide = driftValue * -28.8f;
        t.slide += rot > -90.0f && rot < 90.0f ? rot : 0.0f;
        if (!(t.speed >= 0.0f && t.speed < 500.0f))
            t.speed = 0.0f;
        if (!(t.rpm >= 0.0f && t.rpm < 20000.0f))
            t.rpm = 0.0f;
        uint32_t flags = *(const uint32_t *)(car + CAR_FLAGS);

        // In the air, and the landing's time: the wheels' jolts are left to the game's own landing knock
        t.air = (flags & FLAG_AIR) != 0;
        if (!t.air && game.flying)
            game.landedMs = now;
        game.flying = t.air;
        t.boost = isPlayerNitroActive && isPlayerNitroActive();

        // A gear change while driving (the start line's revs are none)
        int gear = *(const int *)(car + CAR_GEAR);
        if (gear != game.gear)
        {
            if (game.gear > 0 && gear > 0 && t.speed > 5.0f)
            {
                t.shifts++;
                t.shiftSign = gear > game.gear ? 1 : -1;
            }
            game.gear = gear;
        }

        // The walls: a counter set again at each contact. A jump up is a hit; set again frame after frame, a scrape
        int wallMax = 0;
        for (int i = 0; i < 8; i++)
            wallMax = SDL_max(wallMax, *(const int *)(car + CAR_WALLS + i * 4));
        if (wallMax > game.wallMax + 150 && wallMax > 300)
            t.wallHits++;
        game.scrapeFrames = wallMax >= 470 ? game.scrapeFrames + 1 : 0;
        t.scraping = game.scrapeFrames >= 3;
        game.wallMax = wallMax;

        wheelJolts(car, now, &t);

        // The ground under each side, the front wheels the most (they steer); a front wheel going onto another ground
        // knocks it to its side
        float weight[2] = {0.0f, 0.0f};
        float dirt[2] = {0}, grass[2] = {0}, water[2] = {0}, wet[2] = {0}, hard[2] = {0}, edge[2] = {0};
        float frontTouching = 0.0f, frontLoose = 0.0f, frontWater = 0.0f, slope = 0.0f;
        const float *side = (const float *)(car + CAR_SIDE);
        for (int w = 0; w < 4; w++)
        {
            bool touching = (*(const uint32_t *)(car + CAR_WHEEL_CONTACT + w * 4) & 2) != 0;
            int ground = car[CAR_WHEEL_GROUND + w * 4];
            if (WHEEL_FRONT(w))
            {
                int kind = touching ? groundKind(ground) : -1;
                int before = game.lastKind[w];
                if (kind >= 0 && before >= 0 && kind != before)
                {
                    float knock = kind == KIND_HARD ? 0.04f : (kind == KIND_EDGE ? 0.10f : 0.08f);
                    t.kickTotal += (WHEEL_LEFT(w) ? -1.0f : 1.0f) * knock;
                    t.joltTotal += knock;
                }
                game.lastKind[w] = kind;
            }
            if (!touching)
                continue;
            float share = WHEEL_FRONT(w) ? 1.0f : 0.4f;
            int s = WHEEL_LEFT(w) ? 0 : 1;
            weight[s] += share;
            dirt[s] += share * (ground == GROUND_DIRT);
            grass[s] += share * (ground == GROUND_GRASS);
            water[s] += share * (ground == GROUND_WATER || ground == GROUND_SHALLOW);
            wet[s] += share * (ground == GROUND_WET);
            edge[s] += share * (ground == GROUND_EDGE);
            hard[s] += share * (ground != GROUND_ASPHALT && ground != GROUND_WET && groundKind(ground) == KIND_HARD);
            if (WHEEL_FRONT(w))
            {
                frontTouching += 1.0f;
                frontLoose += groundKind(ground) == KIND_LOOSE;
                frontWater += groundKind(ground) == KIND_WATER;
                const float *normal = (const float *)(car + CAR_WHEEL_NORMAL + w * 12);
                float across = dot3(normal, side); // the normal leaning to the left: the ground going down there
                if (normal[1] > 0.5f && across > -0.7f && across < 0.7f)
                    slope += across;
            }
        }
        for (int s = 0; s < 2; s++)
        {
            float share = weight[s] > 0.0f ? 1.0f / weight[s] : 0.0f;
            t.dirt[s] = dirt[s] * share;
            t.grass[s] = grass[s] * share;
            t.water[s] = water[s] * share;
            t.wet[s] = wet[s] * share;
            t.hard[s] = hard[s] * share;
            t.edge[s] = edge[s] * share;
        }
        t.frontLoose = frontTouching > 0.0f ? frontLoose / frontTouching : 0.0f;
        t.frontWater = frontTouching > 0.0f ? frontWater / frontTouching : 0.0f;
        t.slope = frontTouching > 0.0f ? slope / frontTouching : 0.0f;
        t.touching = weight[0] + weight[1] > 0.0f;
    }
    SDL_LockSpinlock(&telemetryLock);
    shared = t;
    SDL_UnlockSpinlock(&telemetryLock);
}

// --- the effects' thread

static struct
{
    Uint64 lastMs;
    uint32_t seed;
    float noise;
    float slideSmooth; // degrees
    float airSmooth;
    float weightSmooth;
    float slopeSmooth;
    int shifts, wallHits;
    Uint64 shiftMs;
    int shiftSign;
    Uint64 hitMs;
    double kickTotal, joltTotal, heaveTotal, objectTotal, objectKickTotal; // the totals already taken
    float kick;    // the wheels' knock now, + to the right, fading
    float jolt;    // their shake now, fading
    float heave;   // the road's wave now, + the body pushed up, fading
    float object;  // an object's rattle, fading
    float objectKick;
    float rpm;      // the revs eased, for their rise
    float revKick;  // the engine's rocking when revved, + to the right, fading
    bool boost;
    Uint64 boostMs;  // the boost's start
    float boostLevel; // its sway's strength, 0..1, eased in and out
} fx;

static float noiseStep(void)
{
    fx.seed = fx.seed * 1664525u + 1013904223u;
    return (float)(fx.seed >> 8) / (float)(1u << 24) * 2.0f - 1.0f;
}

// A vibration offered: the strongest of a tick is the one the wheel's sine plays
static void offerSine(CruisnBlastFfbEffects *out, float strength, float periodMs)
{
    if (strength <= out->sineStrength || strength <= 0.0f)
        return;
    out->sineStrength = strength;
    out->sinePeriodMs = (int)SDL_clamp(periodMs, 4.0f, 1000.0f);
}

void cruisnBlastFfbEffects(uint64_t nowMs, CruisnBlastFfbEffects *out)
{
    memset(out, 0, sizeof(*out));
    float dt = fx.lastMs ? SDL_clamp((float)(nowMs - fx.lastMs) / 1000.0f, 0.0f, 0.1f) : 0.01f;
    fx.lastMs = nowMs;
    if (!fx.seed)
        fx.seed = 0x9e3779b9u;

    SDL_LockSpinlock(&telemetryLock);
    Telemetry t = shared;
    Objects o = objects;
    SDL_UnlockSpinlock(&telemetryLock);
    if (!t.valid)
    {
        // Out of a race: nothing added, the events since then not played at the next one
        fx.shifts = t.shifts;
        fx.wallHits = t.wallHits;
        fx.kickTotal = t.kickTotal;
        fx.joltTotal = t.joltTotal;
        fx.heaveTotal = t.heaveTotal;
        fx.objectTotal = o.total;
        fx.objectKickTotal = o.kick;
        fx.shiftMs = fx.hitMs = 0;
        fx.slideSmooth = 0.0f;
        fx.airSmooth = 0.0f;
        fx.weightSmooth = 0.0f;
        fx.slopeSmooth = 0.0f;
        fx.kick = fx.jolt = fx.heave = fx.object = fx.objectKick = 0.0f;
        fx.rpm = fx.revKick = 0.0f;
        fx.boost = false;
        fx.boostLevel = 0.0f;
        return;
    }

    const EmulatorConfig *config = getConfig();
    float steering = gain(config->cbFfbSteering);
    float drift = gain(config->cbFfbDrift);
    float road = gain(config->cbFfbRoad);
    float engine = gain(config->cbFfbEngine);
    float kerbs = gain(config->cbFfbKerbs);
    float impacts = gain(config->cbFfbImpacts);
    float pace = SDL_clamp(t.speed / FULL_SPEED, 0.0f, 1.0f);
    float right = 0.0f; // the constant, + to the right
    // In the air nothing of these: faded out within 30 ms, so that the flight stays the game's own
    fx.airSmooth += ((t.air ? 1.0f : 0.0f) - fx.airSmooth) * SDL_min(dt / 0.03f, 1.0f);
    float grounded = 1.0f - fx.airSmooth;

    // The steering's weight: light when slow, heavier with the speed, gone in the air; lighter with the front wheels
    // on loose ground or in the water, a little on the wet road (London's puddles come and go under the wheels: eased
    // over 150 ms)
    float wet = (t.wet[0] + t.wet[1]) * 0.5f;
    float grip = (1.0f - 0.1f * wet) * (1.0f - 0.3f * t.frontLoose) * (1.0f - 0.2f * t.frontWater);
    float weight = (0.04f + 0.22f * SDL_powf(pace, 0.8f)) * grip;
    fx.weightSmooth += (weight - fx.weightSmooth) * SDL_min(dt / 0.15f, 1.0f);
    out->springStrength = steering * fx.weightSmooth * grounded;
    out->damperStrength = steering * (0.04f + 0.05f * pace) * grounded;

    // A drift: the wheel drawn towards the counter-steer, from 1.5 degrees of the body's turn, full at 11.5 (the
    // game's drifts reach about 10); the spring's centre moved there, and the tyres' scrub
    fx.slideSmooth += ((t.air ? 0.0f : t.slide) - fx.slideSmooth) * SDL_min(dt / 0.06f, 1.0f);
    float slide = SDL_clamp((SDL_fabsf(fx.slideSmooth) - 1.5f) / 10.0f, 0.0f, 1.0f);
    if (slide > 0.0f && drift > 0.0f)
    {
        float counter = fx.slideSmooth > 0.0f ? 1.0f : -1.0f;
        out->springStrength += drift * 0.12f * slide * grounded;
        out->springCentre = counter * SDL_min(drift, 2.0f) * 0.35f * slide;
        right += counter * drift * 0.10f * slide * grounded;
        offerSine(out, drift * 0.05f * slide * pace * grounded, 30.0f);
    }
    out->springSaturation = SDL_clamp(out->springStrength * 1.6f, 0.0f, 1.0f);

    // The ground under each side, at the speed it is crossed
    float roll = SDL_min(t.speed / 30.0f, 1.0f);
    float dirt = SDL_max(t.dirt[0], t.dirt[1]), grass = SDL_max(t.grass[0], t.grass[1]);
    float water = SDL_max(t.water[0], t.water[1]), hard = SDL_max(t.hard[0], t.hard[1]);
    float edge = SDL_max(t.edge[0], t.edge[1]);
    fx.slopeSmooth += ((t.touching ? t.slope : 0.0f) - fx.slopeSmooth) * SDL_min(dt / 0.1f, 1.0f);
    if (t.touching)
    {
        offerSine(out, road * roll * edge * 0.12f, 25.0f);
        offerSine(out, road * roll * dirt * 0.12f, 40.0f);
        offerSine(out, road * roll * grass * 0.09f, 65.0f);
        offerSine(out, road * roll * water * 0.06f, 90.0f);
        offerSine(out, road * roll * hard * 0.035f, 30.0f); // some other hard ground, coarser than the asphalt
        offerSine(out, road * 0.014f * pace, 22.0f);         // the asphalt's grain
        // The rough ground's bumps, filtered noise; and the pull to the side that is in it, the water's drag the most
        fx.noise += (noiseStep() - fx.noise) * SDL_min(dt / 0.05f, 1.0f);
        right += road * roll * (dirt * 0.10f + grass * 0.07f + edge * 0.08f) * fx.noise;
        float pullLeft = t.dirt[0] * 0.08f + t.grass[0] * 0.06f + t.water[0] * 0.14f;
        float pullRight = t.dirt[1] * 0.08f + t.grass[1] * 0.06f + t.water[1] * 0.14f;
        right += road * roll * (pullRight - pullLeft);
        out->damperStrength += road * water * 0.08f;
        // The road's slope across the car: the wheel drawn downhill (a slope of 0.1, about 6 degrees: 0.05)
        right += road * roll * SDL_clamp(-0.5f * fx.slopeSmooth, -0.12f, 0.12f);
    }

    // The kerbs and the bumps: each wheel's knocks, taken as they come, fading within some 70 ms; their shake 120 ms
    float kick = (float)(t.kickTotal - fx.kickTotal), jolt = (float)(t.joltTotal - fx.joltTotal);
    fx.kickTotal = t.kickTotal;
    fx.joltTotal = t.joltTotal;
    fx.kick = SDL_clamp(fx.kick * SDL_expf(-dt / 0.07f) + kick, -0.8f, 0.8f);
    fx.jolt = SDL_clamp(fx.jolt * SDL_expf(-dt / 0.12f) + jolt * 3.0f, 0.0f, 0.8f);
    right += kerbs * fx.kick;
    offerSine(out, kerbs * fx.jolt, 35.0f);

    // The road's waves: pushed up, the steering heavier and a low thud; over a crest, lighter. Eased over 150 ms
    float heave = (float)(t.heaveTotal - fx.heaveTotal);
    fx.heaveTotal = t.heaveTotal;
    fx.heave = SDL_clamp(fx.heave * SDL_expf(-dt / 0.15f) + heave * 12.0f, -0.6f, 0.6f);
    out->springStrength *= SDL_clamp(1.0f + kerbs * 1.2f * fx.heave * grounded, 0.5f, 1.8f);
    offerSine(out, kerbs * 0.35f * SDL_max(fx.heave, 0.0f) * grounded, 55.0f);

    // The engine: its revs shake the wheel, more on the throttle and slow, the road taking over at speed, at 12 Hz
    // idling to 50 Hz at the top (as fast as the revs, a wheel's motor would barely move); the rev limiter buzzes.
    // Revved hard on the start line or slow, the engine's torque rocks the car: the wheel jerked to the left, back as
    // the revs settle. Not in the air, left as the game makes it
    float rise = fx.rpm > 0.0f && dt > 0.0f ? (t.rpm - fx.rpm) / dt : 0.0f; // revs per second
    fx.rpm = t.rpm;
    float slow = 1.0f - SDL_min(t.speed / 20.0f, 1.0f);
    if (rise > 3000.0f)
        fx.revKick += SDL_min((rise - 3000.0f) / 30000.0f, 0.035f) * slow;
    fx.revKick = SDL_clamp(fx.revKick * SDL_expf(-dt / 0.12f), 0.0f, 0.22f);
    right -= engine * fx.revKick * grounded;
    if (t.rpm > 400.0f && grounded > 0.0f)
    {
        float revs = SDL_clamp((t.rpm - 500.0f) / 7500.0f, 0.0f, 1.0f);
        float shake = engine * (0.04f + 0.06f * revs + 0.06f * t.gas) * (1.0f - 0.5f * pace) * (1.0f - 0.25f * slow) *
                      grounded;
        offerSine(out, shake, 1000.0f / (12.0f + 38.0f * revs));
        if (t.rpm > 7300.0f && t.gas > 0.5f)
            offerSine(out, engine * 0.10f * SDL_min((t.rpm - 7300.0f) / 400.0f, 1.0f) * grounded, 20.0f);
    }
    // The boost: while the nitro burns the wheel sways slowly from side to side, about twice a second and unevenly
    // (two waves), to be held straight; in within 200 ms, out within 300 ms
    if (t.boost && !fx.boost)
        fx.boostMs = nowMs;
    fx.boost = t.boost;
    fx.boostLevel += ((t.boost ? 1.0f : 0.0f) - fx.boostLevel) * SDL_min(dt / (t.boost ? 0.2f : 0.3f), 1.0f);
    if (fx.boostLevel > 0.001f)
    {
        float s = (float)(nowMs - fx.boostMs) / 1000.0f;
        float sway = 0.7f * SDL_sinf(s * 2.0f * SDL_PI_F / 0.55f) + 0.3f * SDL_sinf(s * 2.0f * SDL_PI_F / 0.33f + 1.3f);
        right += engine * 0.30f * fx.boostLevel * sway * grounded;
    }
    // A gear change: one smooth swing there and back, 90 ms
    if (t.shifts != fx.shifts)
    {
        fx.shifts = t.shifts;
        fx.shiftMs = nowMs;
        fx.shiftSign = t.shiftSign;
    }
    if (fx.shiftMs && nowMs - fx.shiftMs < 90)
        right += engine * 0.10f * (float)fx.shiftSign * SDL_sinf((float)(nowMs - fx.shiftMs) * 2.0f * SDL_PI_F / 90.0f);

    // The walls: a rattle at each hit (the game's knock stays), a scrape along one
    if (t.wallHits != fx.wallHits)
    {
        fx.wallHits = t.wallHits;
        fx.hitMs = nowMs;
    }
    if (fx.hitMs && nowMs - fx.hitMs < 400)
        offerSine(out, impacts * 0.22f * SDL_expf(-(float)(nowMs - fx.hitMs) / 120.0f), 30.0f);
    if (t.scraping)
        offerSine(out, impacts * (0.04f + 0.06f * pace), 18.0f);

    // The objects knocked over: a knock from their side (80 ms) and a rattle (120 ms)
    float object = (float)(o.total - fx.objectTotal), objectKick = (float)(o.kick - fx.objectKickTotal);
    fx.objectTotal = o.total;
    fx.objectKickTotal = o.kick;
    fx.objectKick = SDL_clamp(fx.objectKick * SDL_expf(-dt / 0.08f) + objectKick * 0.35f, -0.5f, 0.5f);
    fx.object = SDL_clamp(fx.object * SDL_expf(-dt / 0.12f) + object * 0.25f, 0.0f, 0.5f);
    right += impacts * fx.objectKick;
    offerSine(out, impacts * fx.object, 35.0f);

    out->constant = SDL_clamp(-right, -1.0f, 1.0f); // + to the left
    out->springStrength = SDL_clamp(out->springStrength, 0.0f, 1.0f);
    out->springCentre = SDL_clamp(out->springCentre, -1.0f, 1.0f);
    out->damperStrength = SDL_clamp(out->damperStrength, 0.0f, 1.0f);
    out->sineStrength = SDL_clamp(out->sineStrength, 0.0f, 1.0f);
}
