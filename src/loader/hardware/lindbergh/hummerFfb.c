// Hummer Extreme's physics force feedback (hummerFfb.h). The game asks its drive board for little: the wheel held in
// the centre with one force whatever the speed, a vibration on some grounds, and nothing at all in its menus. These
// effects take the board's place, read from the player's car (clPlayerCar) each frame of a race:
// - the steering's weight: a spring growing with the speed, lighter on loose ground, gone in the air; a damper strong
//   at a standstill (the big tyres on the spot), fading as the car rolls;
// - the counter-steer: in a slide the wheel drawn towards the car's path, the more the faster;
// - the road's waves: the body pushed up makes the wheel heavy with a thud, a crest makes it light; each front wheel's
//   suspension knocks the wheel to its side; the road's slope across the car pulls downhill;
// - the ground under each wheel, the game's own kinds (its ground_bump scripts name them), each with its own feel;
// - the boost: the wheel swayed strongly from side to side, not a rumble;
// - the contacts: another car touching, from the side it is at, as hard as they meet: from the left or the right a
//   knock away from it, ahead a hard jolt there and back, behind a shove with the steering light for a moment; the
//   walls from the velocity's change; landings; the player's takedowns; the crash.
// In the rest of a play (the menus, the loading, the results) the wheel is held lightly in the centre with some damping,
// and each change of the choice is a notch. In the attract it is free.
// The game's world is in decimetres, its speeds in m/s, its race at 30 frames a second.

#include "hummerFfb.h"

#include <SDL3/SDL.h>
#include <string.h>

#include "../../config/config.h"
#include "../../log/log.h"
#include "../../patching/flowControl.h"
#include "outrunFfb.h"

// The game's globals (this version's addresses: the loader knows the functions' names alone)
#define RACE_SERVICE 0x0a783aec   // teSingleton<clRaceService>::sm_instance
#define MENU_CORE 0x0a55dd50      // teSingleton<clMenuCore>::sm_instance
#define BOOKKEEPING 0x0a55dd2c    // teSingleton<clBookkeeping>::sm_instance
#define APPLICATION 0x0a55dd28    // teSingleton<clApplication>::sm_instance
#define LOCAL_TAKEDOWN 0x0a783d04 // clCarObject::_bLocalPlayerTakeDown: the player wrecked another car, a byte
                                  // cleared by the game's devices

// clRace: the players' cars (clCarObject **), the local player's index
#define RACE_CARS 0x13c
#define RACE_LOCAL 0x16c

// clCarObject
#define CAR_PLAYER 0x2c      // clPlayerCar *
#define CAR_STATUS 0x30      // int *: 0 driving, 2 crashed and put back on the road
#define CAR_GAS 0x84         // float, 0..1
#define CAR_TOUCH_TIME 0x10c // float: set above TOUCH_NEW at each touch of a wall or an object, counted down

#define TOUCH_NEW 0.15f

// clPlayerCar
#define PC_REVS 0x10        // float, 0..5000 (the engine's sound)
#define PC_LEFT 0x50        // 3 floats, the body's axis to its left (y up)
#define PC_UP 0x60          // 3 floats, the body's axis up
#define PC_FORWARD 0x70     // 3 floats, the body's axis forwards
#define PC_POSITION 0x100   // 3 floats
#define PC_VELOCITY 0x174   // 3 floats
#define PC_TOUCHING 0x25c   // 4 bytes, a wheel each: on the ground. The wheels: front left, front right, rear left, right
#define PC_GROUND 0x260     // 4 ints, the ground's kind under each wheel: one bit, and 0x80000000 off the course
#define PC_SUSPENSION 0x2b0 // 4 floats, 0 pressed together .. 2.5 hanging
#define PC_TRAVEL 0x2c0     // 4 floats, the suspension's change in the frame, - pressed

// clRaceService: +0x20 the game's rule; in it one entry a car (clCarWork)
#define SERVICE_RULE 0x20
#define RULE_CARS 0x10
#define RULE_CAR_SIZE 0x37c
#define RULE_CAR_COUNT 24 // 0 to 3 the players, then the game's own
#define RULE_STATUS 0x5444 // int, the whole race's: 2 the time over
#define STATUS_TIME_OVER 2
#define WORK_USED 0x0      // byte
#define WORK_BOOST 0x2     // byte: the boost burning
#define WORK_STATUS 0x4    // int: up to 1 racing, 2 the time over, 3 in the goal
#define WORK_POSITION 0x1c // 3 floats
#define WORK_VELOCITY 0x74 // 3 floats

// clBookkeeping: a play on, from the title's Start to the game over (not in the attract nor its demo race)
#define BOOK_PLAYING 0x5 // byte
// clApplication
#define APP_TEST_MODE 0x11 // byte: in the test menu

// clMenuCore: the sounds' numbers (clSEManager::play) the menus play
#define MENU_SOUND_DECIDE 0x54
#define MENU_SOUND_MOVE 0x64

// The name entry's sounds have numbers of their own: the returns of its calls (clNameEntry::stPimpl::run, the letter
// moved either way; ::decide)
#define NAME_MOVE_LEFT 0x082683a3
#define NAME_MOVE_RIGHT 0x0826879e
#define NAME_DECIDE 0x08266ee6

// The faces of a car's box, as the game numbers them
#define FACE_FRONT 0
#define FACE_REAR 1
#define FACE_LEFT 2
#define FACE_RIGHT 3

#define FULL_SPEED 200.0f // km/h at which the speed's effects are full, the game's top without the boost

// The grounds' kinds, by their bit, in the order of the game's scripts (data-hummer/ground_bump, GRDATR_*)
typedef struct
{
    uint32_t bit;
    float grain;  // the vibration's strength at speed
    float period; // its period at speed, ms
    float rough;  // the wheel pulled about
    float drag;   // the pull to the side that is in it, and a thicker steering
    float grip;   // the steering's weight, 1 a hard road's
} Ground;

static const Ground grounds[] = {
    {0x1, 0.030f, 45.0f, 0.06f, 0.00f, 0.92f},      // dirt 1
    {0x2, 0.060f, 60.0f, 0.12f, 0.03f, 0.85f},      // dirt 2, the roughest
    {0x4, 0.030f, 90.0f, 0.06f, 0.12f, 0.70f},      // mud
    {0x8, 0.080f, 18.0f, 0.01f, 0.00f, 1.00f},      // metal mesh
    {0x10, 0.040f, 70.0f, 0.08f, 0.05f, 0.80f},     // grass
    {0x20, 0.025f, 80.0f, 0.04f, 0.08f, 0.85f},     // puddle
    {0x40, 0.050f, 75.0f, 0.10f, 0.14f, 0.70f},     // river
    {0x80, 0.080f, 38.0f, 0.04f, 0.00f, 0.95f},     // wooden planks
    {0x100, 0.025f, 60.0f, 0.06f, 0.05f, 0.65f},    // snow
    {0x200, 0.018f, 80.0f, 0.05f, 0.08f, 0.60f},    // powder snow
    {0x400, 0.035f, 90.0f, 0.08f, 0.12f, 0.55f},    // deep snow
    {0x800, 0.006f, 25.0f, 0.00f, 0.00f, 0.35f},    // ice
    {0x1000, 0.014f, 22.0f, 0.00f, 0.00f, 1.05f},   // asphalt
    {0x2000, 0.060f, 14.0f, 0.00f, 0.00f, 1.00f},   // iron plate
    {0x4000, 0.085f, 42.0f, 0.14f, 0.02f, 0.85f},   // rubble
    {0x20000, 0.070f, 35.0f, 0.10f, 0.00f, 0.95f},  // rock
    {0x40000, 0.060f, 30.0f, 0.02f, 0.00f, 1.00f},  // stone paving
    {0x80000, 0.045f, 55.0f, 0.08f, 0.03f, 0.85f},  // soil
    {0x100000, 0.012f, 28.0f, 0.02f, 0.00f, 0.35f}, // ice 2
    {0x200000, 0.000f, 25.0f, 0.00f, 0.00f, 0.30f}, // oil
};

// What the game's thread read, for the effects' thread
typedef struct
{
    bool valid;
    Uint64 sampledMs; // the race gone (a menu), the samples stop: old ones are none
    float speed;      // km/h over the ground
    float revs;       // 0..1
    float gas;
    float slide; // degrees, + the body turned to the left of its path (the counter-steer to the right)
    float slope; // the road across the car, + its left side higher
    bool boost;
    bool flying;
    // The ground, the front wheels counting more than the rear ones
    float grain, period, rough, grip;
    float drag[2]; // under the left and the right wheels
    // Counted, so that the effects' thread misses none between two of its ticks
    int crashes;
    int takedowns;
    // Summed since the start, impulses the effects' thread takes the growth of
    double waveTotal;  // the body pushed up (+) or let down, m/s
    double wheelTotal; // the front wheels' bumps, + to the right
    double shakeTotal; // all the wheels' bumps
    double sideTotal;  // a contact's knock, + to the right
    double hitTotal;   // its rattle
    double frontTotal;
    double rearTotal;
    double landTotal;
} Telemetry;

static SDL_SpinLock telemetryLock;
static Telemetry shared;

static SDL_AtomicInt menuMoves, menuDecides; // the menus' choice moved, taken

typedef void (*MethodFn)(void *self);
typedef void (*CarHitFn)(void *car, int face, int player, const float *point, const float *push);
typedef int (*SoundFn)(void *manager, int sound, int loop);
static MethodFn updateDeviceOri;
static CarHitFn carHitOri;
static SoundFn soundOri;

bool hummerFfbActive(void)
{
    const EmulatorConfig *config = getConfig();
    return config->cbFfbPhysics && config->crc32 == HUMMER_EXTREME_SBST && updateDeviceOri;
}

static float gain(int percent)
{
    return (float)SDL_clamp(percent, 0, 400) / 100.0f;
}

static float dot3(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static const uint8_t *global(uintptr_t address)
{
    return *(const uint8_t *const *)address;
}

static float readFloat(const uint8_t *object, size_t offset)
{
    return *(const float *)(object + offset);
}

// --- the game's thread

static struct
{
    const uint8_t *car; // the player's clCarObject
    bool last;          // the velocity below from the last frame
    float velocity[3];
    int status;
    uint32_t ground[2]; // the front wheels'
    float touchTime;
    int airFrames;  // all four wheels off the ground since
    int landFrames; // left after a flight, the suspension pressed: the landing
    int quiet;      // frames left after a contact, its next frames not another
    float lastHit;  // that contact's strength
} game;

// A contact's new strength: within the frames after one only what is stronger adds
static float contact(float strength)
{
    float more = strength;
    if (game.quiet > 0)
    {
        more = strength - game.lastHit;
        if (more <= 0.0f)
            return 0.0f;
    }
    game.lastHit = strength;
    game.quiet = 6;
    return more;
}

static const Ground *groundKind(uint32_t bits)
{
    for (size_t i = 0; i < SDL_arraysize(grounds); i++)
        if (bits & grounds[i].bit)
            return &grounds[i];
    return &grounds[0];
}

// A car's entry in the game's rule, the other cars' too
static const uint8_t *carWork(int player)
{
    const uint8_t *service = global(RACE_SERVICE);
    const uint8_t *rule = service ? *(const uint8_t *const *)(service + SERVICE_RULE) : NULL;
    if (!rule || player < 0 || player >= RULE_CAR_COUNT)
        return NULL;
    const uint8_t *work = rule + RULE_CARS + (size_t)player * RULE_CAR_SIZE;
    return work[WORK_USED] ? work : NULL;
}

// The player's race over, the car driving on by itself behind the result (as clGameRule::getRaceStatus)
static bool raceOver(int player)
{
    const uint8_t *work = carWork(player);
    if (!work)
        return false;
    const uint8_t *rule = work - RULE_CARS - (size_t)player * RULE_CAR_SIZE;
    return *(const int *)(work + WORK_STATUS) >= STATUS_TIME_OVER ||
           *(const int *)(rule + RULE_STATUS) == STATUS_TIME_OVER;
}

static Telemetry telemetryNow(void)
{
    SDL_LockSpinlock(&telemetryLock);
    Telemetry t = shared;
    SDL_UnlockSpinlock(&telemetryLock);
    return t;
}

static void telemetryShare(const Telemetry *t)
{
    SDL_LockSpinlock(&telemetryLock);
    shared = *t;
    SDL_UnlockSpinlock(&telemetryLock);
}

// The walls: the velocity changed at once, in the body's axes (measured, per frame: 99 % of the frames below 1.5 m/s
// in all, 2.3 forwards at a start; a wall 2 to 40, always slowing the car or throwing it sideways)
static void wallHit(Telemetry *t, float left, float forward)
{
    float flat = SDL_sqrtf(left * left + forward * forward);
    if (!(flat >= 1.8f && flat <= 100.0f) || forward > SDL_fabsf(left))
        return;
    float strength = contact(SDL_clamp(0.3f + (flat - 1.8f) / 14.0f, 0.0f, 1.0f));
    if (strength <= 0.0f)
        return;
    // Thrown to the left: hit from the right, the wheel knocked to the left with the car
    t->sideTotal -= strength * left / flat;
    t->frontTotal += strength * SDL_max(-forward, 0.0f) / flat;
    t->hitTotal += strength;
}

static void sampleWheels(Telemetry *t, const uint8_t *pc)
{
    const uint8_t *touching = pc + PC_TOUCHING;
    const uint32_t *ground = (const uint32_t *)(pc + PC_GROUND);
    const float *suspension = (const float *)(pc + PC_SUSPENSION);
    const float *travel = (const float *)(pc + PC_TRAVEL);
    float pressed[4];
    int down = 0;
    bool hanging = true;
    for (int w = 0; w < 4; w++)
    {
        down += touching[w] ? 1 : 0;
        hanging = hanging && suspension[w] > 2.3f;
        pressed[w] = SDL_clamp(-travel[w], 0.0f, 1.0f);
    }

    // A flight: every wheel hanging, for some frames (over the bumps a wheel or two leave the ground all the time);
    // the landing after it, as hard as the suspension is pressed
    if (!down && hanging)
        game.airFrames++;
    else
    {
        if (game.airFrames >= 4)
            game.landFrames = 5;
        game.airFrames = 0;
    }
    t->flying = game.airFrames >= 2;
    if (game.landFrames > 0)
    {
        game.landFrames--;
        t->landTotal += (pressed[0] + pressed[1] + pressed[2] + pressed[3]) / 4.0f;
    }
    if (t->flying || game.landFrames > 0)
    {
        game.ground[0] = game.ground[1] = 0;
        return;
    }

    // The bumps (measured, the travel's share pressed: half of the frames below 0.04, 10 % above 0.28, 0.5 the most):
    // a front wheel's knocks the wheel to its side, a rear wheel's only shakes it
    float bump[4];
    for (int w = 0; w < 4; w++)
        bump[w] = SDL_max(pressed[w] - 0.06f, 0.0f);
    t->wheelTotal += bump[1] - bump[0];
    t->shakeTotal += bump[0] + bump[1] + 0.5f * (bump[2] + bump[3]);

    // The ground: the strongest grain of the wheels with its period, the rest the front wheels' two thirds and the
    // rear ones' third
    float rough = 0.0f, grip = 0.0f, grain = 0.0f, period = 30.0f, drag[2] = {0.0f, 0.0f};
    for (int w = 0; w < 4; w++)
    {
        const Ground *kind = groundKind(ground[w]);
        float share = w < 2 ? 1.0f / 3.0f : 1.0f / 6.0f;
        rough += kind->rough * share;
        grip += kind->grip * share;
        drag[w & 1] += kind->drag * share * 2.0f;
        float felt = kind->grain * (w < 2 ? 1.0f : 0.7f);
        if (felt > grain)
        {
            grain = felt;
            period = kind->period;
        }
    }
    t->rough = rough;
    t->grip = grip;
    t->grain = grain;
    t->period = period;
    t->drag[0] = drag[0];
    t->drag[1] = drag[1];
    // A front wheel onto another ground: a knock to its side
    for (int w = 0; w < 2; w++)
    {
        uint32_t now = ground[w] & 0x7fffffffu;
        if (now && game.ground[w] && now != game.ground[w] && t->speed > 20.0f)
        {
            t->wheelTotal += (w == 0 ? -1.0f : 1.0f) * 0.25f;
            t->shakeTotal += 0.3f;
        }
        game.ground[w] = now;
    }
}

static void sample(const uint8_t *race)
{
    int local = *(const int *)(race + RACE_LOCAL);
    if (local < 0 || local >= 4)
        return;
    const uint8_t *const *cars = *(const uint8_t *const *const *)(race + RACE_CARS);
    const uint8_t *car = cars ? cars[local] : NULL;
    const uint8_t *pc = car ? *(const uint8_t *const *)(car + CAR_PLAYER) : NULL;
    const int *status = car ? *(const int *const *)(car + CAR_STATUS) : NULL;
    if (!pc || !status)
        return;
    if (car != game.car)
    {
        memset(&game, 0, sizeof(game));
        game.car = car;
        game.status = *status; // a crash from before is not a new one
    }

    Telemetry t = telemetryNow();
    if (raceOver(local))
    {
        game.last = false; // no contacts either
        t.sampledMs = 0;
        telemetryShare(&t);
        return;
    }
    t.sampledMs = SDL_GetTicks();
    if (*status != game.status && *status == 2)
        t.crashes++;
    if (*(const uint8_t *)LOCAL_TAKEDOWN)
        t.takedowns++;
    game.status = *status;
    t.valid = *status != 2;
    if (!t.valid)
    {
        game.last = false;
        game.quiet = game.airFrames = game.landFrames = 0;
        telemetryShare(&t);
        return;
    }

    const float *velocity = (const float *)(pc + PC_VELOCITY);
    const float *left = (const float *)(pc + PC_LEFT);
    const float *up = (const float *)(pc + PC_UP);
    const float *forward = (const float *)(pc + PC_FORWARD);
    t.speed = SDL_sqrtf(dot3(velocity, velocity)) * 3.6f;
    if (!(t.speed < 1000.0f))
        t.speed = 0.0f;
    t.revs = SDL_clamp(readFloat(pc, PC_REVS) / 5000.0f, 0.0f, 1.0f);
    t.gas = SDL_clamp(readFloat(car, CAR_GAS), 0.0f, 1.0f);
    const uint8_t *work = carWork(local);
    t.boost = work && work[WORK_BOOST];
    t.slope = SDL_clamp(left[1], -0.5f, 0.5f);

    // The slide: the path's angle to the body (measured: below 1 degree straight on, 8 in half of the turns, 25 to 50
    // in the slides)
    float across = dot3(velocity, left), along = dot3(velocity, forward);
    t.slide = t.speed > 15.0f ? -SDL_atan2f(across, SDL_fabsf(along)) * 180.0f / SDL_PI_F : 0.0f;
    if (!(t.slide > -90.0f && t.slide < 90.0f))
        t.slide = 0.0f;

    if (game.quiet > 0)
        game.quiet--;
    sampleWheels(&t, pc);
    if (game.last)
    {
        float change[3];
        for (int i = 0; i < 3; i++)
            change[i] = velocity[i] - game.velocity[i];
        wallHit(&t, dot3(change, left), dot3(change, forward));
        // The road's waves (measured, per frame: a quarter of the frames above 0.37 m/s, a dip or a crest 0.7 to 1.4)
        float heave = dot3(change, up);
        if (!t.flying && SDL_fabsf(heave) > 0.05f && SDL_fabsf(heave) < 20.0f)
            t.waveTotal += SDL_clamp(heave, -2.0f, 2.0f);
    }
    memcpy(game.velocity, velocity, sizeof(game.velocity));
    game.last = true;

    // A wall or an object brushed without slowing the car: a light rattle
    float touchTime = readFloat(car, CAR_TOUCH_TIME);
    if (touchTime > TOUCH_NEW && touchTime > game.touchTime && t.speed > 10.0f)
        t.hitTotal += contact(0.25f);
    game.touchTime = touchTime;

    telemetryShare(&t);
}

// Each frame of a race, where the game drives its own devices: the car read first. Not with the option off: nobody takes
// the totals then, and they would all come at once when it is switched on
static void updateDeviceHook(void *race)
{
    if (hummerFfbActive())
        sample(race);
    else
        game.car = NULL; // no contacts either, and all read anew at the next start
    updateDeviceOri(race);
}

// Another car touches one (player: that other one's number, its point and its push in the world), each frame they do
static void carHitHook(void *car, int face, int player, const float *point, const float *push)
{
    carHitOri(car, face, player, point, push);
    if (car != game.car || !game.last || game.status == 2)
        return;
    const uint8_t *pc = *(const uint8_t *const *)(game.car + CAR_PLAYER);
    const float *position = (const float *)(pc + PC_POSITION);
    const float *velocity = (const float *)(pc + PC_VELOCITY);
    const uint8_t *other = carWork(player);
    float d[3], meet = 0.0f;
    for (int i = 0; i < 3; i++)
        d[i] = (other ? ((const float *)(other + WORK_POSITION))[i] : point[i]) - position[i];
    float distance = SDL_sqrtf(dot3(d, d));
    if (other && distance > 1.0f && distance < 150.0f)
    {
        float rel[3];
        for (int i = 0; i < 3; i++)
            rel[i] = ((const float *)(other + WORK_VELOCITY))[i] - velocity[i];
        meet = SDL_max(-dot3(rel, d) / distance, 0.0f);
    }
    // Where it is, in the two cars' size (about 24 wide, 48 long)
    float left = dot3(d, (const float *)(pc + PC_LEFT)) / 24.0f;
    float ahead = dot3(d, (const float *)(pc + PC_FORWARD)) / 48.0f;
    if (face == FACE_FRONT || face == FACE_REAR)
        left *= 0.5f;
    else if (face == FACE_LEFT || face == FACE_RIGHT)
        ahead *= 0.5f;
    // Still touching: one knock, then the bodies rubbing along each other
    bool rubbing = game.quiet > 0;
    float strength = contact(0.35f + 0.65f * SDL_clamp(meet / 10.0f, 0.0f, 1.0f));
    float size = SDL_max(SDL_fabsf(left) + SDL_fabsf(ahead), 0.01f);
    Telemetry t = telemetryNow();
    if (rubbing)
    {
        game.quiet = 6;
        t.hitTotal += 0.05f * SDL_min(t.speed / 60.0f, 1.0f);
    }
    t.sideTotal += strength * left / size; // from the left: the wheel knocked to the right
    if (ahead > 0.0f)
        t.frontTotal += strength * ahead / size;
    else
        t.rearTotal -= strength * ahead / size;
    t.hitTotal += strength * (ahead < -SDL_fabsf(left) ? 0.5f : 1.0f);
    telemetryShare(&t);
}

// A sound effect played: the menus' own for the choice moved and taken
static int soundHook(void *manager, int sound, int loop)
{
    const uint8_t *core = global(MENU_CORE);
    uintptr_t caller = (uintptr_t)__builtin_return_address(0);
    if (core && sound >= 0 && hummerFfbActive())
    {
        if (sound == *(const int *)(core + MENU_SOUND_MOVE))
            SDL_AddAtomicInt(&menuMoves, 1);
        else if (sound == *(const int *)(core + MENU_SOUND_DECIDE))
            SDL_AddAtomicInt(&menuDecides, 1);
        // The name entry's, by their callers
        else if (caller == NAME_MOVE_LEFT || caller == NAME_MOVE_RIGHT)
            SDL_AddAtomicInt(&menuMoves, 1);
        else if (caller == NAME_DECIDE)
            SDL_AddAtomicInt(&menuDecides, 1);
    }
    return soundOri(manager, sound, loop);
}

// A method to hook, starting as it should: push ebp; mov ebp, esp
static uint8_t *method(const char *name)
{
    uint8_t *address = (uint8_t *)findStaticFnAddr(name);
    return address && address[0] == 0x55 && address[1] == 0x89 && address[2] == 0xe5 ? address : NULL;
}

void hummerFfbInstall(void)
{
    uint8_t *device = method("_ZN6clRace12updateDeviceEv");
    uint8_t *hit = method("_ZN11clCarObject15setCarHitState_EN5clOBB17emObbSurfaceIndexEN15nsHummerGameDef"
                          "10emPlayerIdERKN8nsSystem6nsMath10clVector3fES8_");
    uint8_t *sound = method("_ZN11clSEManager4playEib");
    if (!device || !hit || !sound)
    {
        log_warn("Hummer Extreme: the game not as expected, no physics force feedback");
        return;
    }
    // The whole instructions at each start: the car's two push edi, esi, ebx after the frame, the sound loads its
    // manager
    carHitOri = (CarHitFn)trampolineHook(hit, (void *)carHitHook, 6);
    soundOri = (SoundFn)trampolineHook(sound, (void *)soundHook, 6);
    updateDeviceOri = (MethodFn)trampolineHook(device, (void *)updateDeviceHook, 6);
    if (!carHitOri || !soundOri || !updateDeviceOri)
        log_warn("Hummer Extreme: not every part hooked, the physics force feedback incomplete");
}

// --- the effects' thread

static struct
{
    Uint64 lastMs;
    uint32_t seed;
    float noise;
    float slide; // degrees, eased
    float weight, damper, slope, air;
    double waveTotal, wheelTotal, shakeTotal, sideTotal, hitTotal, frontTotal, rearTotal, landTotal; // already taken
    float wave, wheel, shake, side, hit, front, rear, land;                                          // now, fading
    Uint64 joltMs; // the start of a contact's ahead or behind
    int crashes, takedowns;
    Uint64 crashMs, takedownMs;
    bool boost;
    Uint64 boostMs;
    float boostLevel;
    bool played;     // a play since the start
    float menuLevel; // the menus' hold, eased
    int moves, decides;
    Uint64 notchMs;
    bool notchDecide;
    int notchSign;
} fx;

static float noiseStep(void)
{
    fx.seed = fx.seed * 1664525u + 1013904223u;
    return (float)(fx.seed >> 8) / (float)(1u << 24) * 2.0f - 1.0f;
}

// A vibration offered: the strongest of a tick is the one the wheel's sine plays
static void offerSine(HummerFfbEffects *out, float strength, float periodMs)
{
    if (strength <= out->sineStrength || strength <= 0.0f)
        return;
    out->sineStrength = strength;
    out->sinePeriodMs = (int)SDL_clamp(periodMs, 4.0f, 1000.0f);
}

static void ease(float *value, float target, float dt, float seconds)
{
    *value += (target - *value) * SDL_min(dt / seconds, 1.0f);
}

// What a total grew by since the last tick
static float grown(double total, double *taken)
{
    float more = (float)(total - *taken);
    *taken = total;
    return more;
}

// An impulse's effect now: the rest of the earlier ones, fading, and what is new, within -most .. most
static void pulse(float *value, float dt, float seconds, float more, float most)
{
    float now = *value * SDL_expf(-dt / seconds) + more;
    *value = SDL_clamp(now, -most, most);
}

static void raceEffects(const Telemetry *t, Uint64 now, float dt, HummerFfbEffects *out)
{
    const EmulatorConfig *config = getConfig();
    float steering = gain(config->cbFfbSteering);
    float drift = gain(config->cbFfbDrift);
    float road = gain(config->cbFfbRoad);
    float engine = gain(config->cbFfbEngine);
    float kerbs = gain(config->cbFfbKerbs);
    float impacts = gain(config->cbFfbImpacts);
    float pace = SDL_clamp(t->speed / FULL_SPEED, 0.0f, 1.2f);
    float right = 0.0f; // the constant, + to the right

    // In the air the wheels steer nothing
    ease(&fx.air, t->flying ? 1.0f : 0.0f, dt, t->flying ? 0.10f : 0.05f);
    float grounded = 1.0f - fx.air;

    // The steering's weight: light when slow, heavier with the speed, the ground's grip, eased over 150 ms. The
    // resistance: thick at a standstill, gone by 50 km/h, a little back at speed against a wheel swinging by itself
    float weight = (0.06f + 0.46f * SDL_powf(pace, 0.8f)) * t->grip * (1.0f - 0.8f * fx.air);
    ease(&fx.weight, weight, dt, 0.15f);
    float standing = 1.0f - SDL_min(t->speed / 50.0f, 1.0f);
    float resist = (0.08f + 0.06f * pace + 0.46f * standing * standing + road * 0.5f * (t->drag[0] + t->drag[1])) *
                   (1.0f - 0.7f * fx.air);
    ease(&fx.damper, resist, dt, 0.10f);
    out->springStrength = steering * fx.weight;
    out->damperStrength = steering * fx.damper;

    // The counter-steer: from 3 degrees of slide, full at 30, the more the faster (full from 120 km/h)
    ease(&fx.slide, t->slide, dt, 0.06f);
    float slide = SDL_clamp((SDL_fabsf(fx.slide) - 3.0f) / 27.0f, 0.0f, 1.0f) * SDL_min(t->speed / 120.0f, 1.2f);
    if (slide > 0.0f && drift > 0.0f)
    {
        float counter = fx.slide > 0.0f ? 1.0f : -1.0f;
        out->springStrength += drift * 0.14f * slide * grounded;
        out->springCentre = counter * SDL_min(drift, 2.0f) * 0.40f * slide * grounded;
        right += counter * drift * 0.12f * slide * grounded;
        offerSine(out, drift * 0.04f * slide * grounded, 32.0f); // the tyres' scrub
    }

    // The ground: its grain, quicker with the speed; the rough ones pull the wheel about; the soft ones draw it to
    // the side that is in them; the road's slope draws it downhill (a slope of 0.1, about 6 degrees: 0.05)
    float roll = SDL_min(t->speed / 80.0f, 1.0f) * grounded;
    offerSine(out, road * roll * t->grain, t->period * (1.5f - 0.5f * SDL_min(pace, 1.0f)));
    ease(&fx.noise, noiseStep(), dt, 0.05f);
    right += road * roll * t->rough * fx.noise * 1.4f;
    right += road * roll * 1.2f * (t->drag[1] - t->drag[0]);
    ease(&fx.slope, t->slope, dt, 0.10f);
    right += road * roll * SDL_clamp(0.5f * fx.slope, -0.12f, 0.12f);

    // The road's waves: pushed up, the steering heavier with a low heave, felt straight on too; over a crest, lighter
    pulse(&fx.wave, dt, 0.15f, grown(t->waveTotal, &fx.waveTotal) * 0.32f, 0.8f);
    out->springStrength *= SDL_clamp(1.0f + kerbs * 1.1f * fx.wave * grounded, 0.45f, 1.6f);
    out->damperStrength *= SDL_clamp(1.0f + kerbs * 0.8f * fx.wave * grounded, 0.4f, 1.6f);
    offerSine(out, kerbs * 0.40f * SDL_max(fx.wave - 0.08f, 0.0f) * grounded, 70.0f);
    // Each wheel's bumps: the knock to its side fades within some 60 ms, the shake 90 ms
    pulse(&fx.wheel, dt, 0.06f, grown(t->wheelTotal, &fx.wheelTotal) * 0.45f, 0.35f);
    pulse(&fx.shake, dt, 0.09f, grown(t->shakeTotal, &fx.shakeTotal) * 0.10f, 0.25f);
    float over = SDL_min(t->speed / 40.0f, 1.0f) * grounded;
    right += kerbs * fx.wheel * over;
    offerSine(out, kerbs * fx.shake * over, 38.0f);

    // The engine: its revs at 14 to 45 Hz, more on the throttle and slow, the road taking over
    float shake = engine * (0.012f + 0.014f * t->revs + 0.016f * t->gas) * (1.0f - 0.7f * SDL_min(pace, 1.0f));
    offerSine(out, shake, 1000.0f / (14.0f + 31.0f * t->revs));

    // The boost: a strong sway from side to side, about twice a second and unevenly (two waves), to be held straight
    if (t->boost && !fx.boost)
        fx.boostMs = now;
    fx.boost = t->boost;
    ease(&fx.boostLevel, t->boost ? 1.0f : 0.0f, dt, t->boost ? 0.15f : 0.30f);
    if (fx.boostLevel > 0.001f)
    {
        float s = (float)(now - fx.boostMs) / 1000.0f;
        float sway = 0.7f * SDL_sinf(s * 2.0f * SDL_PI_F / 0.50f) + 0.3f * SDL_sinf(s * 2.0f * SDL_PI_F / 0.31f + 1.3f);
        right += engine * 0.38f * fx.boostLevel * sway * (1.0f - 0.5f * fx.air);
    }

    // The contacts. From a side: a knock away from it, 110 ms, with the rattle of every contact, 160 ms. Ahead: a
    // hard jolt there and back, 90 ms each. Behind: a slow shove, the steering light until it is over
    pulse(&fx.side, dt, 0.11f, grown(t->sideTotal, &fx.sideTotal) * 0.85f, 0.95f);
    pulse(&fx.hit, dt, 0.16f, grown(t->hitTotal, &fx.hitTotal) * 0.40f, 0.55f);
    float front = grown(t->frontTotal, &fx.frontTotal), rear = grown(t->rearTotal, &fx.rearTotal);
    if (front > 0.05f || rear > 0.05f)
        fx.joltMs = now;
    pulse(&fx.front, dt, 0.12f, front * 0.65f, 0.75f);
    pulse(&fx.rear, dt, 0.22f, rear * 0.55f, 0.65f);
    float age = (float)(now - fx.joltMs);
    right += impacts * fx.side;
    right += impacts * fx.front * SDL_sinf(age * 2.0f * SDL_PI_F / 90.0f);
    right += impacts * 0.6f * fx.rear * SDL_sinf(age * 2.0f * SDL_PI_F / 260.0f);
    out->springStrength *= SDL_clamp(1.0f - impacts * 1.2f * fx.rear, 0.2f, 1.0f);
    offerSine(out, impacts * fx.hit, 28.0f);
    // A landing: a thud, the wheel heavy for a moment
    pulse(&fx.land, dt, 0.15f, grown(t->landTotal, &fx.landTotal) * 0.60f, 0.60f);
    offerSine(out, impacts * fx.land, 60.0f);
    out->springStrength *= 1.0f + impacts * fx.land;
    // Another car wrecked by the player: a jolt to each side and a rattle, 350 ms
    if (fx.takedownMs && now - fx.takedownMs < 350)
    {
        float s = (float)(now - fx.takedownMs), fade = SDL_expf(-s / 140.0f);
        right += impacts * 0.45f * fade * SDL_sinf(s * 2.0f * SDL_PI_F / 120.0f);
        offerSine(out, impacts * 0.35f * fade, 32.0f);
    }

    out->constant = -right; // + to the left
    out->springSaturation = out->springStrength * 1.6f;
}

// The wheel held lightly in the centre, and a notch each time the game clicks the choice along: a knock back against
// the turn that moved it, firmer when the choice is taken
static void menuEffects(Uint64 now, float level, HummerFfbEffects *out)
{
    float menu = gain(getConfig()->cbFfbMenu);
    out->springStrength = menu * 0.14f * level;
    out->springSaturation = out->springStrength * 1.5f;
    out->damperStrength = menu * 0.12f * level;

    int moves = SDL_GetAtomicInt(&menuMoves), decides = SDL_GetAtomicInt(&menuDecides);
    if (moves != fx.moves || decides != fx.decides)
    {
        float position = outrunFfbSteering();
        fx.notchMs = now;
        fx.notchDecide = decides != fx.decides;
        fx.notchSign = position > 0.05f ? -1 : (position < -0.05f ? 1 : (fx.notchSign > 0 ? -1 : 1));
    }
    if (fx.notchMs && now - fx.notchMs < 60)
    {
        float strength = menu * (fx.notchDecide ? 0.18f : 0.13f);
        if (now - fx.notchMs < (fx.notchDecide ? 50u : 35u))
            out->constant = -strength * (float)fx.notchSign;
        offerSine(out, strength * 0.5f, fx.notchDecide ? 25.0f : 15.0f);
    }
}

bool hummerFfbEffects(uint64_t nowMs, HummerFfbEffects *out)
{
    memset(out, 0, sizeof(*out));
    bool resumed = nowMs - fx.lastMs > 250; // switched on again, or after a pause: what is left from before is old
    float dt = fx.lastMs ? SDL_clamp((float)(nowMs - fx.lastMs) / 1000.0f, 0.0f, 0.1f) : 0.01f;
    fx.lastMs = nowMs;
    if (!fx.seed)
        fx.seed = 0x9e3779b9u;

    Telemetry t = telemetryNow();
    const uint8_t *book = global(BOOKKEEPING), *application = global(APPLICATION);
    bool play = book && book[BOOK_PLAYING];
    bool test = application && application[APP_TEST_MODE];
    bool race = play && t.sampledMs && (nowMs < t.sampledMs || nowMs - t.sampledMs < 250);
    if (t.crashes != fx.crashes)
        fx.crashMs = nowMs;
    if (t.takedowns != fx.takedowns)
        fx.takedownMs = nowMs;
    fx.crashes = t.crashes;
    fx.takedowns = t.takedowns;

    // The board's own in the test menu and until the first play. After it the game leaves its servo on in the attract,
    // the wheel held hard: free here
    fx.played = fx.played || play;
    bool instead = fx.played && !test;
    ease(&fx.menuLevel, play && !race ? 1.0f : 0.0f, dt, 0.30f);
    if (race && t.valid && !resumed)
        raceEffects(&t, nowMs, dt, out);
    else
    {
        // Not driving: the events since then not played at the next start
        fx.waveTotal = t.waveTotal;
        fx.wheelTotal = t.wheelTotal;
        fx.shakeTotal = t.shakeTotal;
        fx.sideTotal = t.sideTotal;
        fx.hitTotal = t.hitTotal;
        fx.frontTotal = t.frontTotal;
        fx.rearTotal = t.rearTotal;
        fx.landTotal = t.landTotal;
        fx.wave = fx.wheel = fx.shake = fx.side = fx.hit = fx.front = fx.rear = fx.land = 0.0f;
        fx.slide = fx.weight = fx.boostLevel = fx.air = 0.0f;
        fx.boost = false;
        fx.takedownMs = 0;
        if (race) // the crash: the game has the car, the wheel nearly free
            out->damperStrength = gain(getConfig()->cbFfbSteering) * 0.12f;
        else if (fx.menuLevel > 0.001f)
            menuEffects(nowMs, fx.menuLevel, out);
    }
    fx.moves = SDL_GetAtomicInt(&menuMoves);
    fx.decides = SDL_GetAtomicInt(&menuDecides);

    // The crash: a jolt to each side and a heavy rattle, fading over 600 ms
    if (race && fx.crashMs && nowMs - fx.crashMs < 600)
    {
        float s = (float)(nowMs - fx.crashMs), fade = gain(getConfig()->cbFfbImpacts) * SDL_expf(-s / 200.0f);
        out->constant += 0.55f * fade * SDL_sinf(s * 2.0f * SDL_PI_F / 140.0f);
        offerSine(out, 0.40f * fade, 30.0f);
    }

    out->constant = SDL_clamp(out->constant, -1.0f, 1.0f);
    out->springStrength = SDL_clamp(out->springStrength, 0.0f, 1.0f);
    out->springSaturation = SDL_clamp(out->springSaturation, 0.0f, 1.0f);
    out->springCentre = SDL_clamp(out->springCentre, -1.0f, 1.0f);
    out->damperStrength = SDL_clamp(out->damperStrength, 0.0f, 1.0f);
    out->sineStrength = SDL_clamp(out->sineStrength, 0.0f, 1.0f);
    return instead;
}
