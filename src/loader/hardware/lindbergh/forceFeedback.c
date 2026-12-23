#include <SDL3/SDL.h>
#include <SDL3/SDL_haptic.h>
#include <stdio.h>
#include <string.h>

#include "forceFeedback.h"
#include "../../config/config.h"
#include "../../input/sdlInput.h"
#include "../../log/log.h"
#include "../../agent/agent.h"
#include "netOutputs.h"
#include "outrunFfb.h"
#include "../rawthrills/cruisnBlastFfb.h"
#include "hummerFfb.h"
#include "srtvFfb.h"

static int effect_id = -1;
extern SDLControllers sdlJoysticks;

// Wheel mode: devices without LEFTRIGHT rumble but with real force effects (FFB wheels, vJoy). The drive board is
// emulated as the Sega servo board (RS422) of the cabinet: its commands set the board's parameters, and the wheel's
// constant, spring, damper and sine effects follow them. Protocol: BackForceFeeder's DRIVEBOARD.md, "Sega
// servoboard".
// The game's thread only updates the board and wakes the FFB thread, which alone talks to the wheel: a slow wheel (a
// DirectInput call can block for milliseconds) never holds the game back, and the effects it could not send in time
// give way to the latest ones.
// The effects go to one device, FFB_DEVICE's or the first controller's, wherever the steering is read. The board
// follows the game's frames whatever the device, so a device chosen in the settings plays the board's state at once.
static SDL_Haptic *ffbHaptic = NULL;
static bool ffbHapticOwned = false; // opened by its name: closed when the effects leave it
static SDL_Mutex *wheelLock = NULL; // held while talking to the device: a change of device waits for the FFB thread
static bool wheelMode = false;      // the device is a wheel (no LEFTRIGHT rumble): it plays the board's effects
static int wheelConstantId = -1;
static int wheelSpringId = -1;
static int wheelDamperId = -1;
static Uint16 wheelDamperType = SDL_HAPTIC_DAMPER;
static int wheelSineId = -1;
static SDL_Mutex *boardLock = NULL;
static SDL_Condition *boardChanged = NULL;
static SDL_Thread *wheelThread = NULL;
static bool wheelQuit = false;
static bool wheelPaused = false; // Tab settings open: the game waits, the wheel goes limp
static bool agentBoard = false;  // the agent mode with no device touched: the board model kept for its journal only
static SDL_AtomicInt gameAlive;  // SDL_GetTicks at the last picture of the game (sdlFfbGameAlive), 0 before the first
static SDL_AtomicInt ffbStopped; // the game ends (sdlFfbStop): no device opened or played again

static int SDLCALL wheelThreadMain(void *data);

// The servo board's parameters, on its 7-bit scales
typedef struct
{
    bool enabled;      // 80 xx 01: effects on
    bool shortMode;    // 80 01 xx: the torque drops about 240 ms after the last frame
    int maxForce;      // 81: cap of every output
    int gain;          // 83: an output is its value times gain/127
    int torque;        // 84, centred: + pushes the wheel to the left
    int sineFrequency; // 85, in half Hertz
    int sineAmplitude; // 85
    int damperSpeed;   // 86
    int damperParam;   // 86
    int springOffset;  // 87, centred encoder counts: + to the left, 128 is about 90 degrees
    int holdHalf;      // F1: Hummer's hold, its force at half the wheel's travel
    int holdFull;      // F1: its force at full travel
    bool holdCurveSet; // an F1 since the reset
    bool springOn;     // 88 00 xx
    int springForce;   // 8B
    bool springForceSet; // an 8B since the reset
    bool springAimed;    // an 87 since the reset: Hummer's board holds the wheel there
    bool enableSet;      // an 80 since the reset
    Uint64 lastFrameMs;
    bool torqueDropped;
    // The parameter table, 16 pages of 16 values of 14 bits, written by 9D index page then 9E value. A page holds
    // a duration at index 0 and torque samples around 0x80 after it, which FB plays (DRIVEBOARD.md, "Reading the
    // parameters back").
    Uint16 pages[16][16];
    int selectedIndex; // 9D, -1 for none
    int selectedPage;
    bool dirty; // changed since the FFB thread last sent the effects
} ServoBoard;

static ServoBoard board;

// The page FB is playing
typedef struct
{
    bool playing;
    int page;
    int sign; // FB's bit 0x10 plays the page the other way
    Uint64 startMs;
    int index; // the sample being played
    int level; // the sample, centred, + to the left like 84
} PagePlayer;

static PagePlayer player;

// The board as it powers up or after FF 00 00: its registers read cold on a bench, effects off until 80.
static void boardReset(void)
{
    memset(&board, 0, sizeof(board));
    board.maxForce = 0x40;
    board.gain = 0x40;
    board.damperSpeed = 1;
    board.springOn = true;
    board.lastFrameMs = SDL_GetTicks();
    // Silent pages until the game writes its own
    for (int page = 0; page < 16; page++)
    {
        board.pages[page][0] = 0x10;
        for (int index = 1; index < 16; index++)
            board.pages[page][index] = 0x80;
    }
    board.selectedIndex = -1;
    board.dirty = true;
    memset(&player, 0, sizeof(player));
}

static bool hapticUsable(SDL_Haptic *haptic)
{
    return (SDL_GetHapticFeatures(haptic) & (SDL_HAPTIC_LEFTRIGHT | SDL_HAPTIC_CONSTANT)) != 0;
}

// Created stopped: the FFB thread starts each effect with its first parameters
static int wheelCreateEffect(SDL_Haptic *haptic, SDL_HapticEffect *effect)
{
    int id = SDL_CreateHapticEffect(haptic, effect);
    if (id < 0)
        log_warn("FFB: Cannot create effect 0x%x: %s", effect->type, SDL_GetError());
    return id < 0 ? -1 : id;
}

// The games repeat their frames (OutRun sends 80 01 01 every frame at startup): an effect is sent to the wheel only
// when it changes, and started only when it is not playing, to spare the USB link. Each is a synchronous HID report
// in DirectInput. An update that fails stops the effect, which is sent and started again at the next change.
#define WHEEL_EFFECTS 8
static SDL_HapticEffect wheelSent[WHEEL_EFFECTS];
static bool wheelSentValid[WHEEL_EFFECTS];
static bool wheelPlaying[WHEEL_EFFECTS];
// Windows can take the exclusive access to a DirectInput wheel away while the game runs (a Fanatec ClubSport V2.5
// loses it once the game's window draws): SDL acquires the device again at the next update, which reports success,
// but the acquiring stops every effect of the device. Asked every quarter second, a device that reports its effects'
// status has each one that should play and does not started again.
static bool wheelStatus = false; // the device reports its effects' status (SDL_HAPTIC_STATUS)
static Uint64 wheelChecked[WHEEL_EFFECTS];
static int wheelRestarts = 0;
static int wheelFailures = 0; // the failed updates in the log: an unplugged wheel fails each of them until SDL says so

// The effects put on a wheel: one for each of the board's forces it can play
static void wheelCreate(SDL_Haptic *haptic)
{
    unsigned int features = SDL_GetHapticFeatures(haptic);
    SDL_HapticEffect effect;

    memset(wheelSentValid, 0, sizeof(wheelSentValid));
    memset(wheelPlaying, 0, sizeof(wheelPlaying));
    memset(wheelChecked, 0, sizeof(wheelChecked));
    wheelStatus = (features & SDL_HAPTIC_STATUS) != 0;

    if (features & SDL_HAPTIC_GAIN)
        SDL_SetHapticGain(haptic, 100);
    if (features & SDL_HAPTIC_AUTOCENTER)
        SDL_SetHapticAutocenter(haptic, 0);

    memset(&effect, 0, sizeof(effect));
    effect.type = SDL_HAPTIC_CONSTANT;
    effect.constant.direction.type = SDL_HAPTIC_STEERING_AXIS;
    effect.constant.length = SDL_HAPTIC_INFINITY;
    wheelConstantId = wheelCreateEffect(haptic, &effect);

    if (features & SDL_HAPTIC_SPRING)
    {
        memset(&effect, 0, sizeof(effect));
        effect.type = SDL_HAPTIC_SPRING;
        effect.condition.direction.type = SDL_HAPTIC_STEERING_AXIS;
        effect.condition.length = SDL_HAPTIC_INFINITY;
        wheelSpringId = wheelCreateEffect(haptic, &effect);
    }

    // The board's 86 is a damper; a wheel without one gets a friction instead
    wheelDamperType = (features & SDL_HAPTIC_DAMPER) ? SDL_HAPTIC_DAMPER : SDL_HAPTIC_FRICTION;
    if (features & wheelDamperType)
    {
        memset(&effect, 0, sizeof(effect));
        effect.type = wheelDamperType;
        effect.condition.direction.type = SDL_HAPTIC_STEERING_AXIS;
        effect.condition.length = SDL_HAPTIC_INFINITY;
        wheelDamperId = wheelCreateEffect(haptic, &effect);
    }

    if (features & SDL_HAPTIC_SINE)
    {
        memset(&effect, 0, sizeof(effect));
        effect.type = SDL_HAPTIC_SINE;
        effect.periodic.direction.type = SDL_HAPTIC_STEERING_AXIS;
        effect.periodic.length = SDL_HAPTIC_INFINITY;
        effect.periodic.period = 50;
        wheelSineId = wheelCreateEffect(haptic, &effect);
    }

    log_warn("FFB: Wheel mode (constant=%d spring=%d %s=%d sine=%d)", wheelConstantId, wheelSpringId,
             wheelDamperType == SDL_HAPTIC_DAMPER ? "damper" : "friction", wheelDamperId, wheelSineId);
}

// The effects leave the device: stopped and destroyed
static void wheelDestroy(SDL_Haptic *haptic)
{
    int *ids[] = {&wheelConstantId, &wheelSpringId, &wheelDamperId, &wheelSineId};
    for (size_t i = 0; i < SDL_arraysize(ids); i++)
    {
        if (*ids[i] < 0)
            continue;
        SDL_StopHapticEffect(haptic, *ids[i]);
        SDL_DestroyHapticEffect(haptic, *ids[i]);
        *ids[i] = -1;
    }
    memset(wheelSentValid, 0, sizeof(wheelSentValid));
    memset(wheelPlaying, 0, sizeof(wheelPlaying));
}

static void wheelUpdate(int id, const SDL_HapticEffect *effect)
{
    if (id < 0 || id >= WHEEL_EFFECTS)
        return;
    Uint64 now = SDL_GetTicks();
    if (wheelStatus && wheelPlaying[id] && now - wheelChecked[id] >= 250)
    {
        wheelChecked[id] = now;
        if (!SDL_GetHapticEffectStatus(ffbHaptic, id))
        {
            if (wheelRestarts++ < 20)
                log_warn("FFB: effect %d had stopped on the device: started again", id);
            wheelPlaying[id] = false; // started again below with its parameters
            wheelSentValid[id] = false;
        }
    }
    if (wheelSentValid[id] && wheelPlaying[id] && memcmp(&wheelSent[id], effect, sizeof(*effect)) == 0)
        return;
    if (!SDL_UpdateHapticEffect(ffbHaptic, id, effect))
    {
        if (wheelFailures++ < 20)
            log_warn("FFB: Cannot update effect %d: %s", id, SDL_GetError());
        SDL_StopHapticEffect(ffbHaptic, id);
        wheelSentValid[id] = false;
        wheelPlaying[id] = false;
        return;
    }
    wheelSent[id] = *effect;
    wheelSentValid[id] = true;
    if (!wheelPlaying[id])
        wheelPlaying[id] = SDL_RunHapticEffect(ffbHaptic, id, 1);
}

// force: -1.0 (full right) .. 1.0 (full left)
static void wheelConstant(float force)
{
    if (wheelConstantId < 0 || !ffbHaptic)
        return;
    SDL_HapticEffect effect;
    memset(&effect, 0, sizeof(effect));
    effect.type = SDL_HAPTIC_CONSTANT;
    effect.constant.direction.type = SDL_HAPTIC_STEERING_AXIS;
    effect.constant.length = SDL_HAPTIC_INFINITY;
    effect.constant.level = (Sint16)(SDL_clamp(force, -1.0f, 1.0f) * 32767.0f);
    wheelUpdate(wheelConstantId, &effect);
}

// strength, saturation: 0.0 .. 1.0; centre: -1.0 (left end of the axis) .. 1.0 (right end)
static void wheelCondition(int id, Uint16 type, float strength, float saturation, float centre)
{
    if (id < 0 || !ffbHaptic)
        return;
    Sint16 coeff = (Sint16)(SDL_clamp(strength, 0.0f, 1.0f) * 32767.0f);
    Uint16 sat = (Uint16)(SDL_clamp(saturation, 0.0f, 1.0f) * 65535.0f);
    SDL_HapticEffect effect;
    memset(&effect, 0, sizeof(effect));
    effect.type = type;
    effect.condition.direction.type = SDL_HAPTIC_STEERING_AXIS;
    effect.condition.length = SDL_HAPTIC_INFINITY;
    effect.condition.right_sat[0] = sat;
    effect.condition.left_sat[0] = sat;
    effect.condition.right_coeff[0] = coeff;
    effect.condition.left_coeff[0] = coeff;
    effect.condition.center[0] = (Sint16)(SDL_clamp(centre, -1.0f, 1.0f) * 32767.0f);
    wheelUpdate(id, &effect);
}

static void wheelSine(float strength, int periodMs)
{
    if (wheelSineId < 0 || wheelSineId >= WHEEL_EFFECTS || !ffbHaptic)
        return;
    if (strength <= 0.0f)
    {
        if (wheelPlaying[wheelSineId])
            SDL_StopHapticEffect(ffbHaptic, wheelSineId);
        wheelPlaying[wheelSineId] = false;
        return;
    }
    SDL_HapticEffect effect;
    memset(&effect, 0, sizeof(effect));
    effect.type = SDL_HAPTIC_SINE;
    effect.periodic.direction.type = SDL_HAPTIC_STEERING_AXIS;
    effect.periodic.length = SDL_HAPTIC_INFINITY;
    effect.periodic.period = (Uint16)SDL_clamp(periodMs, 1, 0xFFFF);
    effect.periodic.magnitude = (Sint16)(SDL_clamp(strength, 0.0f, 1.0f) * 32767.0f);
    wheelUpdate(wheelSineId, &effect);
}

// The game's own gain ([Game.<short name>] FFB_GAIN) as a factor; 0, AUTO: the gain 83 it asks made up for, as the
// strong motor of its cabinet would (83 at 64, half its scale, gives 2)
static float gameGain(void)
{
    int percent = getConfig()->ffbGameGain;
    if (percent > 0)
        return (float)percent / 100.0f;
    return board.gain > 0 ? 127.0f / (float)board.gain : 1.0f;
}

// An output of the board as a fraction of the wheel's strength: the value, on the board's 0..127 scale, times the
// gain 83/127, held within the cap 81 (measured on a board: the cap applies after the gain), then FFB_STRENGTH and the
// game's own gain. The wheel's calls hold the result within its range.
static float boardOutput(float value)
{
    float out = value * (float)board.gain / 127.0f;
    out = SDL_clamp(out, -(float)board.maxForce, (float)board.maxForce);
    return out / 127.0f * (float)getConfig()->ffbStrength / 100.0f * gameGain();
}

// Index 0 of a page taken as the duration of each sample, in milliseconds. OutRun writes 0x10 in all its pages,
// whose alternating samples then vibrate at about 16 Hz. Not measured on a board.
static Uint64 pagePeriodMs(void)
{
    int period = board.pages[player.page][0];
    return (Uint64)(period > 0 ? SDL_min(period, 1000) : 16);
}

// FB 00 pp: play page pp & 0F, the other way with bit 0x10, on top of the torque of 84
static void pagePlay(uint8_t code, Uint64 now)
{
    player.playing = true;
    player.page = code & 0x0F;
    player.sign = (code & 0x10) ? -1 : 1;
    player.startMs = now;
    player.index = 1;
    player.level = player.sign * ((int)board.pages[player.page][1] - 0x80);
    board.dirty = true;
}

// The board's own timing at now: the sample of the page being played, and the torque the short mode drops. Returns
// the milliseconds until the next change, -1 for none. The sample follows the time, so a wheel that held the FFB
// thread back skips samples rather than playing the page late.
static Sint32 boardTimers(Uint64 now)
{
    Sint32 wait = -1;
    if (player.playing)
    {
        Uint64 period = pagePeriodMs();
        Uint64 step = (now - player.startMs) / period;
        int index = step < 15 ? 1 + (int)step : 16;
        if (index != player.index)
        {
            player.index = index;
            player.level = index < 16 ? player.sign * ((int)board.pages[player.page][index] - 0x80) : 0;
            board.dirty = true;
        }
        if (index < 16)
            wait = (Sint32)(player.startMs + (step + 1) * period - now);
        else
            player.playing = false;
    }
    if (board.shortMode && !board.torqueDropped && board.torque != 0)
    {
        Uint64 idle = now - board.lastFrameMs;
        if (idle > 240)
        {
            board.torqueDropped = true;
            board.dirty = true;
        }
        else if (wait < 0 || (Sint32)(241 - idle) < wait)
            wait = (Sint32)(241 - idle);
    }
    return wait;
}

// The wheel's effects for the board's state, computed under the lock and sent after it
typedef struct
{
    float constant;
    float springStrength;
    float springSaturation;
    float springCentre;
    float damperStrength;
    float sineStrength;
    int sinePeriodMs;
} WheelEffects;

// An effect's own gain from the settings (FFB_CONSTANT_GAIN...), in percent, as a factor
static float effectGain(int percent)
{
    return (float)SDL_max(percent, 0) / 100.0f;
}

// A sine is felt stronger on a real board than a torque of the same level, and the games ask for small ones (5 to 30
// of 127 in Initial D). Not measured on a board: set by feel on a cabinet's wheel, in Initial D 4 and 5.
#define SINE_SCALE 3.0f

// Each effect is the board's output times its own gain; the wheel's calls then hold it within the device's range
static WheelEffects boardEffects(void)
{
    WheelEffects effects;
    if (wheelPaused)
    {
        memset(&effects, 0, sizeof(effects));
        return effects;
    }
    const EmulatorConfig *config = getConfig();
    int torque = board.torqueDropped ? 0 : board.torque;
    float level = board.enabled ? (float)SDL_clamp(torque + player.level, -127, 127) : 0.0f;
    // The board's + is to the left, like SDL's: the steering axis is the cartesian (1, 0), a force coming from the
    // right (0x4000 on Linux, 90 degrees in DirectInput as vJoy reports it), so a positive level pushes to the left
    float sign = config->ffbInvert ? -1.0f : 1.0f;
    effects.constant = sign * boardOutput(level) * effectGain(config->ffbConstantGain);

    // The spring's gain scales its stiffness and its saturation, the most force it gives
    float springGain = effectGain(config->ffbSpringGain);
    // A game that aims the wheel (87) without ever giving the force (8B) nor turning the effects on (80), as Hummer's
    // test menu after its reset (FF): the board moves the wheel there by itself, here with half its force, as the
    // other parameters' defaults. After an 80 the hold below takes its place, and none with the effects off:
    // Hummer turns them off between its menus and a race, where an 87 is already there from the second play on
    bool positioning = board.springAimed && !board.springForceSet && !board.enableSet;
    int springForce = positioning ? 0x40 : board.springForce;
    effects.springStrength =
        ((board.enabled || positioning) && board.springOn) ? boardOutput((float)springForce) * springGain : 0.0f;
    effects.springSaturation = boardOutput(127.0f) * springGain;
    // 128 counts, about 90 degrees, taken as two thirds of the half travel of a 270 degree wheel
    effects.springCentre = -(float)board.springOffset / 128.0f * (2.0f / 3.0f);
    // Hummer's board holds the wheel at the position of 87 (clSteerDualDevice::initCenter: 0, 128, 255 in its test
    // menu, 128 again and again in a race) while its servo is on (80 01 01). In a race with the force curve of F1
    // (setTRQCurveHalfPoint: 0.10 and 0.15 of the motor's force, times the cabinet's force level, 0.9 by default:
    // F1 0B 11), read as the force at half the travel and at full travel, the name's "half point": a spring reaching
    // the first at half travel, capped at the second. F1 00 00 is no hold: the game sends it before it calibrates the
    // wheel with torques, and fades to it when the other driver takes over. No F1 at all is taken as the board's own
    // full hold, not measured. FFB_CENTRING_SPRING scales it (Hummer 100 %, else 0); its 100 % is 3.5 times the curve,
    // as strong as the cabinet's wheel feels (the user, on a Fanatec ClubSport V2.5); a spring the game sent itself
    // (8B) is taken when stronger
    float holdScale = (float)SDL_clamp(config->ffbCentringSpring, 0, 400) / 100.0f * 3.5f * springGain;
    float hold = boardOutput(board.holdCurveSet ? (float)board.holdHalf * 2.0f : 127.0f) * holdScale;
    if (board.enabled && board.springAimed && hold > effects.springStrength)
    {
        effects.springStrength = hold;
        effects.springSaturation = boardOutput(board.holdCurveSet ? (float)board.holdFull : 127.0f) * holdScale;
        effects.springCentre = -(float)board.springOffset / 128.0f * (2.0f / 3.0f);
    }

    // Behaves like the ratio of its two parameters: 86 10 7F strong, 86 40 40 light, 86 xx 00 none. The ratio is
    // followed under 10 too: a damper that starts to oscillate under 08 (DRIVEBOARD.md) suggests one that still grows
    // there. Not measured on a board
    float ratio = 16.0f / (float)SDL_max(board.damperSpeed, 1);
    effects.damperStrength =
        board.enabled ? boardOutput((float)board.damperParam * ratio) * effectGain(config->ffbDamperGain) : 0.0f;

    if (!board.enabled || board.sineFrequency == 0 || board.sineAmplitude == 0)
    {
        effects.sineStrength = 0.0f;
        effects.sinePeriodMs = 0;
    }
    else
    {
        effects.sineStrength = boardOutput((float)board.sineAmplitude * SINE_SCALE) * effectGain(config->ffbSineGain);
        effects.sinePeriodMs = 2000 / board.sineFrequency;
    }
    return effects;
}

static FfbBoardEffectsFn otherBoard = NULL; // the game's board when it is not Sega's (sdlFfbBoard)

// Another board's effects, on its own full scale, as the servo board's are once its gain and cap applied
static WheelEffects otherBoardEffects(Uint64 now)
{
    WheelEffects effects;
    memset(&effects, 0, sizeof(effects));
    if (wheelPaused || !otherBoard)
        return effects;
    FfbBoardEffects b;
    memset(&b, 0, sizeof(b));
    otherBoard(now, &b);
    const EmulatorConfig *config = getConfig();
    float strength = (float)SDL_max(config->ffbStrength, 0) / 100.0f *
                     (config->ffbGameGain > 0 ? (float)config->ffbGameGain / 100.0f : 1.0f);
    float sign = config->ffbInvert ? -1.0f : 1.0f;
    float springGain = effectGain(config->ffbSpringGain);
    effects.constant = sign * b.constant * strength * effectGain(config->ffbConstantGain);
    effects.springStrength = b.springStrength * strength * springGain;
    effects.springSaturation = strength * springGain;
    effects.springCentre = b.springCentre; // as the servo board's 87: FFB_INVERT turns the torque, not the axis
    effects.damperStrength = b.damperStrength * strength * effectGain(config->ffbDamperGain);
    effects.sineStrength = b.sineStrength * strength * effectGain(config->ffbSineGain);
    effects.sinePeriodMs = b.sinePeriodMs > 0 ? b.sinePeriodMs : 100;
    return effects;
}

// The game's own board: Sega's servo board, or the one given to sdlFfbBoard
static WheelEffects gameBoardEffects(Uint64 now)
{
    return otherBoard ? otherBoardEffects(now) : boardEffects();
}

void sdlFfbBoard(FfbBoardEffectsFn effects)
{
    otherBoard = effects;
}

void sdlFfbBoardUpdate(bool (*update)(void *data), void *data)
{
    if (!boardLock)
    {
        update(data);
        return;
    }
    SDL_LockMutex(boardLock);
    bool changed = update(data);
    FfbBoardEffects b;
    memset(&b, 0, sizeof(b));
    if (changed)
    {
        board.dirty = true;
        SDL_SignalCondition(boardChanged);
        if (otherBoard)
            otherBoard(SDL_GetTicks(), &b);
    }
    SDL_UnlockMutex(boardLock);
    // A gamepad rumbles each change for a moment, as the servo board's 84 and 85 frames make it
    if (changed && !wheelMode && !agentBoard && !wheelPaused)
    {
        float vibration = SDL_clamp(b.sineStrength, 0.0f, 1.0f);
        sdlFfbRumble(SDL_min(SDL_max(b.constant, 0.0f) + vibration, 1.0f),
                     SDL_min(SDL_max(-b.constant, 0.0f) + vibration, 1.0f), 100);
    }
}

// A physics force feedback's effects in the board's stead, FFB_STRENGTH and FFB_INVERT applied
static WheelEffects insteadEffects(const WheelEffects *car)
{
    const EmulatorConfig *config = getConfig();
    float strength = (float)SDL_max(config->ffbStrength, 0) / 100.0f;
    float sign = config->ffbInvert ? -1.0f : 1.0f;
    WheelEffects effects;
    effects.constant = sign * car->constant * strength;
    effects.springStrength = car->springStrength * strength;
    effects.springSaturation = SDL_min(car->springSaturation * strength, 1.0f);
    effects.springCentre = sign * car->springCentre;
    effects.damperStrength = car->damperStrength * strength;
    effects.sineStrength = car->sineStrength * strength;
    effects.sinePeriodMs = car->sinePeriodMs;
    return effects;
}

// OutRun's physics force feedback (FFB_PHYSICS, outrunFfb.c) in the board's stead: the car's effects, the game's
// pages the board plays on top, FFB_STRENGTH and FFB_INVERT applied; under the board's lock
#define PHYSICS_TICK_MS 10
static WheelEffects physicsEffects(Uint64 now)
{
    WheelEffects effects;
    memset(&effects, 0, sizeof(effects));
    if (wheelPaused)
        return effects;
    OutrunFfbPage page = {player.playing, player.page, player.level};
    OutrunFfbEffects c;
    outrunFfbEffects(now, &page, &c);
    WheelEffects car = {c.constant, c.springStrength, c.springSaturation, c.springCentre,
                        c.damperStrength, c.sineStrength, c.sinePeriodMs};
    return insteadEffects(&car);
}

// Hummer Extreme's (FFB_PHYSICS, hummerFfb.c): in the board's stead, the board's own in the test menu
static WheelEffects hummerEffects(Uint64 now)
{
    HummerFfbEffects c;
    if (wheelPaused || !hummerFfbEffects(now, &c))
        return boardEffects();
    WheelEffects car = {c.constant, c.springStrength, c.springSaturation, c.springCentre,
                        c.damperStrength, c.sineStrength, c.sinePeriodMs};
    return insteadEffects(&car);
}

// Cruis'n Blast's and SEGA Race TV's physics force feedback (FFB_PHYSICS, cruisnBlastFfb.c, srtvFfb.c) on top of the
// board's: the game's own torque kept, the car's effects added, FFB_STRENGTH and FFB_INVERT applied to them; under
// the board's lock
static WheelEffects onTopEffects(const WheelEffects *car, Uint64 now)
{
    WheelEffects effects = gameBoardEffects(now);
    const EmulatorConfig *config = getConfig();
    float strength = (float)SDL_max(config->ffbStrength, 0) / 100.0f;
    float sign = config->ffbInvert ? -1.0f : 1.0f;
    effects.constant += sign * car->constant * strength;
    // The board's spring and sine (Cruis'n Blast's board plays neither) give way to the car's when these are
    // stronger; its damper (Race TV's board sends one) is kept under the car's
    if (car->springStrength * strength > effects.springStrength)
    {
        effects.springStrength = car->springStrength * strength;
        effects.springSaturation = SDL_min(car->springSaturation * strength, 1.0f);
        effects.springCentre = sign * car->springCentre;
    }
    effects.damperStrength += car->damperStrength * strength;
    if (car->sineStrength * strength > effects.sineStrength)
    {
        effects.sineStrength = car->sineStrength * strength;
        effects.sinePeriodMs = car->sinePeriodMs;
    }
    return effects;
}

// The effects are infinite: a game that freezes (Championship Tuning Race, 5 s when the other cabinet leaves a linked
// race) would leave its last torque on the wheel, up to the full force. Without a picture for SILENT_MS, about the
// board's own delay in its short mode, the wheel is let go; the force then comes back over RETURN_MS, as the game may
// resume with its strongest torque
#define SILENT_MS 300
#define RETURN_MS 400
#define RETURN_STEP_MS 10
static bool gameSilent = false;
static Uint64 returnStart = 0;
static float forceShare = 1.0f; // of every effect sent to the wheel

// The share of the force at now; returns the milliseconds until it is to be looked at again
static Sint32 silenceTimer(Uint64 now)
{
    Uint32 alive = (Uint32)SDL_GetAtomicInt(&gameAlive);
    if (alive == 0)
        return SILENT_MS;
    Sint32 silent = (Sint32)((Uint32)now - alive); // below 0: a picture since now was read
    float share = 1.0f;
    Sint32 wait = SILENT_MS - SDL_max(silent, 0);
    if (silent >= SILENT_MS)
    {
        if (!gameSilent)
            log_info("FFB: no picture from the game for %d ms: the wheel let go", silent);
        gameSilent = true;
        share = 0.0f;
        wait = RETURN_STEP_MS;
    }
    else
    {
        if (gameSilent)
            returnStart = now;
        gameSilent = false;
        Uint64 since = now - returnStart;
        if (returnStart != 0 && since < RETURN_MS)
        {
            share = (float)(since / RETURN_STEP_MS * RETURN_STEP_MS) / (float)RETURN_MS;
            wait = (Sint32)(RETURN_STEP_MS - since % RETURN_STEP_MS);
        }
    }
    if (share != forceShare)
    {
        forceShare = share;
        board.dirty = true;
    }
    return wait;
}

static void effectsScale(WheelEffects *effects, float share)
{
    effects->constant = SDL_clamp(effects->constant, -1.0f, 1.0f) * share;
    effects->springStrength = SDL_clamp(effects->springStrength, 0.0f, 1.0f) * share;
    effects->springSaturation = SDL_clamp(effects->springSaturation, 0.0f, 1.0f) * share;
    effects->damperStrength = SDL_clamp(effects->damperStrength, 0.0f, 1.0f) * share;
    effects->sineStrength = SDL_clamp(effects->sineStrength, 0.0f, 1.0f) * share;
}

static WheelEffects cruisnBlastEffects(Uint64 now)
{
    if (wheelPaused)
        return gameBoardEffects(now);
    CruisnBlastFfbEffects c;
    cruisnBlastFfbEffects(now, &c);
    WheelEffects car = {c.constant, c.springStrength, c.springSaturation, c.springCentre,
                        c.damperStrength, c.sineStrength, c.sinePeriodMs};
    return onTopEffects(&car, now);
}

static WheelEffects srtvEffects(Uint64 now)
{
    if (wheelPaused)
        return gameBoardEffects(now);
    SrtvFfbEffects c;
    srtvFfbEffects(now, &c);
    WheelEffects car = {c.constant, c.springStrength, c.springSaturation, c.springCentre,
                        c.damperStrength, c.sineStrength, c.sinePeriodMs};
    return onTopEffects(&car, now);
}

static void wheelSend(const WheelEffects *effects)
{
    wheelConstant(effects->constant);
    wheelCondition(wheelSpringId, SDL_HAPTIC_SPRING, effects->springStrength, effects->springSaturation,
                   effects->springCentre);
    wheelCondition(wheelDamperId, wheelDamperType, effects->damperStrength, 1.0f, 0.0f);
    wheelSine(effects->sineStrength, effects->sinePeriodMs);
}

// The FFB thread: sleeps until the board changes or its next timed change, then sends the latest effects. Only the
// copy of the board's state is made under the lock, never a call to the wheel.
static int SDLCALL wheelThreadMain(void *data)
{
    (void)data;
    bool physics = false;
    bool cruisnBlast = false;
    Uint64 physicsNext = 0;
    SDL_LockMutex(boardLock);
    while (!wheelQuit)
    {
        Uint64 now = SDL_GetTicks();
        Sint32 wait = boardTimers(now);
        Sint32 silenceWait = silenceTimer(now);
        if (wait < 0 || silenceWait < wait)
            wait = silenceWait;
        // FFB_PHYSICS can be switched at any time: once off, the board's state must be sent again. OutRun's and
        // Hummer's leave the board's effects out; Cruis'n Blast's and Race TV's are added to them, so the board's
        // changes do not wait for the next tick
        bool cruisnBlastNow = cruisnBlastFfbActive() || srtvFfbActive();
        bool physicsNow = outrunFfbActive() || hummerFfbActive() || cruisnBlastNow;
        if (physicsNow != physics || cruisnBlastNow != cruisnBlast)
        {
            physics = physicsNow;
            cruisnBlast = cruisnBlastNow;
            physicsNext = now;
            board.dirty = true;
        }
        if (physics && now < physicsNext && !(cruisnBlast && board.dirty))
        {
            SDL_WaitConditionTimeout(boardChanged, boardLock, (Sint32)(physicsNext - now));
            continue;
        }
        if (!physics && !board.dirty)
        {
            SDL_WaitConditionTimeout(boardChanged, boardLock, wait);
            continue;
        }
        board.dirty = false;
        WheelEffects effects;
        if (cruisnBlast)
        {
            effects = srtvFfbActive() ? srtvEffects(now) : cruisnBlastEffects(now);
            physicsNext = now + PHYSICS_TICK_MS;
        }
        else if (physics)
        {
            effects = hummerFfbActive() ? hummerEffects(now) : physicsEffects(now);
            physicsNext = now + PHYSICS_TICK_MS;
        }
        else
            effects = gameBoardEffects(now);
        if (forceShare < 1.0f)
            effectsScale(&effects, forceShare);
        SDL_UnlockMutex(boardLock);
        // SDL's joystick lock first: SDL_UpdateJoysticks holds it while it reads the controllers, the same
        // DirectInput device as the wheel's effects on Windows. An effect sent during that read hung both threads
        // inside DirectInput (OutRun's start, its torques every frame while the wheel turned: the window frozen).
        // The same order as sdlFfbControllersChanged's
        SDL_LockJoysticks();
        SDL_LockMutex(wheelLock);
        if (wheelMode)
            wheelSend(&effects);
        SDL_UnlockMutex(wheelLock);
        SDL_UnlockJoysticks();
        SDL_LockMutex(boardLock);
    }
    SDL_UnlockMutex(boardLock);
    return 0;
}

// One 4-byte frame from the game: opcode, two 7-bit values, checksum. Runs on the game's thread: it only updates the
// board and wakes the FFB thread.
static void sdlFfbWheelDriveboard(const unsigned char *buffer)
{
    int centred = ((buffer[1] & 0x7F) << 7 | (buffer[2] & 0x7F)) - 0x80;
    Uint64 now = SDL_GetTicks();

    SDL_LockMutex(boardLock);
    board.lastFrameMs = now;
    if (board.torqueDropped) // any frame keeps the torque of the short mode, and an 84 after a drop is taken again
    {
        board.torqueDropped = false;
        board.dirty = true;
    }

    switch (buffer[0])
    {
        case 0x80: // effect mode: 00 permanent / 01 short, then 01 enable / 00 disable
            board.shortMode = buffer[1] != 0;
            board.enabled = buffer[2] != 0;
            board.enableSet = true;
            board.dirty = true;
            break;
        case 0x81: // maximum force, forward / backward of the wheel's motion: the first byte caps both ways
            board.maxForce = buffer[1] & 0x7F;
            board.dirty = true;
            break;
        case 0x83: // global gain
            board.gain = buffer[1] & 0x7F;
            board.dirty = true;
            break;
        case 0x84: // constant torque
            board.torque = centred;
            board.dirty = true;
            break;
        case 0x85: // sine: frequency in half Hertz, amplitude; either at 0 stops it
            board.sineFrequency = buffer[1] & 0x7F;
            board.sineAmplitude = buffer[2] & 0x7F;
            board.dirty = true;
            break;
        case 0x86: // damper: a first parameter of 0 is stored as 1
            board.damperSpeed = (buffer[1] & 0x7F) ? (buffer[1] & 0x7F) : 1;
            board.damperParam = buffer[2] & 0x7F;
            board.dirty = true;
            break;
        case 0x87: // spring centre; Hummer: the position its board holds the wheel at
            board.springOffset = centred;
            board.springAimed = true;
            board.dirty = true;
            break;
        case 0x88: // spring: 00 enable, 01 disable
            board.springOn = buffer[1] == 0;
            board.dirty = true;
            break;
        case 0x8B: // spring force
            board.springForce = buffer[1] & 0x7F;
            board.springForceSet = true;
            board.dirty = true;
            break;
        case 0xF1: // Hummer: the force curve its board holds 87's position with (setTRQCurveHalfPoint)
            board.holdHalf = buffer[1] & 0x7F;
            board.holdFull = buffer[2] & 0x7F;
            board.holdCurveSet = true;
            board.dirty = true;
            break;
        case 0x9D: // select a parameter: index, page
            board.selectedIndex = (buffer[1] < 16 && buffer[2] < 16) ? buffer[1] : -1;
            board.selectedPage = buffer[2];
            break;
        case 0x9E: // write the selected parameter, 14 bits
            if (board.selectedIndex >= 0)
                board.pages[board.selectedPage][board.selectedIndex] = (Uint16)((buffer[1] & 0x7F) << 7 | (buffer[2] & 0x7F));
            break;
        case 0xFB: // play a page of the parameter table (OutRun: collisions)
            pagePlay(buffer[2], now);
            break;
        case 0xFF: // reset: the board back to its defaults, effects off
            boardReset();
            break;
        default: // 82, 89, 8A, F0, FA, FC, FD: no force of their own
            break;
    }
    if (board.dirty)
        SDL_SignalCondition(boardChanged);
    SDL_UnlockMutex(boardLock);
}

// The board model, updated from the game's frames. thread: the FFB thread that sends its effects to the device; the
// agent mode with no device touched keeps the model alone, for the agent's journal.
static void boardInit(bool thread)
{
    boardLock = SDL_CreateMutex();
    boardChanged = SDL_CreateCondition();
    wheelLock = SDL_CreateMutex();
    boardReset();
    if (!thread)
    {
        agentBoard = true;
        return;
    }
    wheelThread = SDL_CreateThread(wheelThreadMain, "FFB", NULL);
    if (!wheelThread)
        log_error("FFB: Cannot start the FFB thread: %s", SDL_GetError());
}

int sdlFfbAgentEffects(float effects[5])
{
    if (!boardLock)
        return 0;
    SDL_LockMutex(boardLock);
    Uint64 ticks = SDL_GetTicks();
    boardTimers(ticks);
    WheelEffects now = srtvFfbActive()          ? srtvEffects(ticks)
                       : cruisnBlastFfbActive() ? cruisnBlastEffects(ticks)
                       : outrunFfbActive()      ? physicsEffects(ticks)
                       : hummerFfbActive()      ? hummerEffects(ticks)
                                                : gameBoardEffects(ticks);
    SDL_UnlockMutex(boardLock);
    effects[0] = now.constant;
    effects[1] = now.springStrength;
    effects[2] = now.damperStrength;
    effects[3] = now.sineStrength;
    effects[4] = -now.springCentre; // +1 left, as the agent's steering
    return 1;
}

int sdlFfbNameMatches(const char *device, const char *name)
{
    if (!device || !name)
        return 0;
    while (*device == ' ')
        device++;
    while (*name == ' ')
        name++;
    size_t deviceLength = strlen(device);
    size_t nameLength = strlen(name);
    while (deviceLength > 0 && device[deviceLength - 1] == ' ')
        deviceLength--;
    while (nameLength > 0 && name[nameLength - 1] == ' ')
        nameLength--;
    return deviceLength == nameLength && SDL_strncasecmp(device, name, nameLength) == 0;
}

int sdlFfbAutomatic(const char *name)
{
    return sdlFfbNameMatches(name, "") || sdlFfbNameMatches(name, "AUTO");
}

// The first connected force feedback device of that name, opened here; NULL for none
static SDL_Haptic *ffbOpenNamed(const char *name)
{
    int count = 0;
    SDL_HapticID *ids = SDL_GetHaptics(&count);
    for (int i = 0; ids && i < count; i++)
    {
        if (!sdlFfbNameMatches(SDL_GetHapticNameForID(ids[i]), name))
            continue;
        SDL_Haptic *haptic = SDL_OpenHaptic(ids[i]);
        if (haptic && hapticUsable(haptic))
        {
            SDL_free(ids);
            return haptic;
        }
        if (haptic)
            SDL_CloseHaptic(haptic);
    }
    SDL_free(ids);
    return NULL;
}

// The automatic choice: the first controller's force feedback device, else the first of the others' (a button box or
// pedals first in the list have none: the wheel after them is taken)
static SDL_Haptic *ffbAutomatic(void)
{
    for (int i = 0; i < MAX_JOYSTICKS; i++)
        if (sdlJoysticks.haptics[i])
            return sdlJoysticks.haptics[i];
    return NULL;
}

// The device FFB_DEVICE names, opened here (owned). AUTO, or a name not connected, is the automatic choice, as without
// the setting, until the named device is plugged in (sdlFfbControllersChanged).
static SDL_Haptic *ffbOpen(const char *name, bool *owned)
{
    *owned = false;
    if (sdlFfbAutomatic(name))
        return ffbAutomatic();
    SDL_Haptic *haptic = ffbOpenNamed(name);
    if (haptic)
    {
        *owned = true;
        return haptic;
    }
    log_warn("FFB: FFB_DEVICE \"%s\" is not connected or has no usable force feedback: the first controller's is used "
             "until it is plugged in",
             name);
    return ffbAutomatic();
}

static bool hapticConnected(SDL_Haptic *haptic)
{
    SDL_HapticID id = SDL_GetHapticID(haptic);
    bool found = false;
    int count = 0;
    SDL_HapticID *ids = SDL_GetHaptics(&count);
    for (int i = 0; ids && i < count; i++)
        found = found || ids[i] == id;
    SDL_free(ids);
    return found;
}

// The effects go to haptic from now on: the old device's stopped and destroyed, the new one's created, then the FFB
// thread plays the board's state on it. A wheel plays the board's forces, a device with LEFTRIGHT rumbles.
static void ffbUse(SDL_Haptic *haptic, bool owned)
{
    if (haptic && SDL_GetAtomicInt(&ffbStopped))
    {
        if (owned && haptic != ffbHaptic)
            SDL_CloseHaptic(haptic);
        return;
    }
    SDL_LockMutex(wheelLock);
    if (ffbHaptic)
    {
        if (wheelMode)
            wheelDestroy(ffbHaptic);
        else if (effect_id >= 0)
            SDL_DestroyHapticEffect(ffbHaptic, effect_id);
        if (ffbHapticOwned)
            SDL_CloseHaptic(ffbHaptic);
    }
    effect_id = -1;
    wheelFailures = 0;
    ffbHaptic = haptic;
    ffbHapticOwned = owned;
    wheelMode = haptic && !(SDL_GetHapticFeatures(haptic) & SDL_HAPTIC_LEFTRIGHT);
    if (wheelMode)
        wheelCreate(haptic);
    SDL_UnlockMutex(wheelLock);

    if (haptic)
        log_warn("FFB: Effects sent to %s", SDL_GetHapticName(haptic));
    if (haptic && !wheelMode)
        sdlFfbRumble(1.0f, 1.0f, 200);
    SDL_LockMutex(boardLock);
    board.dirty = true;
    SDL_SignalCondition(boardChanged);
    SDL_UnlockMutex(boardLock);
}

void sdlFfbSelect(const char *name)
{
    if (!wheelThread) // not started yet: the game's start reads FFB_DEVICE
        return;
    bool owned;
    SDL_Haptic *haptic = ffbOpen(name, &owned);
    if (haptic == ffbHaptic)
    {
        // The same device: its effects stay, one reference alone kept on it
        if (owned && ffbHapticOwned)
            SDL_CloseHaptic(haptic);
        else if (owned)
            ffbHapticOwned = true;
        return;
    }
    ffbUse(haptic, owned);
}

// What a slot's device was before it left, to give it back its place
static bool slotFromJoystick[MAX_JOYSTICKS]; // opened from the slot's own controller
static bool slotLost[MAX_JOYSTICKS];
static char slotName[MAX_JOYSTICKS][FFB_DEVICE_NAME];

static SDL_Joystick *slotJoystick(int i)
{
    return sdlJoysticks.controllers[i] ? SDL_GetGamepadJoystick(sdlJoysticks.controllers[i]) : sdlJoysticks.joysticks[i];
}

// The controller is asked first: the devices of SDL's own drivers (Logitech's wheels) are never in its haptic list
static bool slotGone(int i)
{
    if (slotFromJoystick[i])
    {
        SDL_Joystick *joy = slotJoystick(i);
        return !joy || !SDL_JoystickConnected(joy);
    }
    return !hapticConnected(sdlJoysticks.haptics[i]);
}

// The devices that left are closed: each update would fail, and the wheel could not be opened again (DirectInput's
// exclusive access)
static void ffbDevicesLeft(void)
{
    for (int i = 0; i < MAX_JOYSTICKS; i++)
    {
        SDL_Haptic *haptic = sdlJoysticks.haptics[i];
        if (!haptic || !slotGone(i))
            continue;
        const char *name = SDL_GetHapticName(haptic);
        SDL_strlcpy(slotName[i], name ? name : "", sizeof(slotName[i]));
        slotLost[i] = true;
        log_warn("FFB: the device of controller %d (%s) unplugged", i, slotName[i]);
        if (haptic == ffbHaptic)
            ffbUse(NULL, false);
        SDL_CloseHaptic(haptic);
        sdlJoysticks.haptics[i] = NULL;
    }
    if (ffbHapticOwned && !hapticConnected(ffbHaptic))
    {
        log_warn("FFB: \"%s\" unplugged: the automatic choice is used until it is plugged in again", getConfig()->ffbDevice);
        ffbUse(NULL, false);
    }
}

static void slotReopen(int i)
{
    SDL_Joystick *joy = slotJoystick(i);
    SDL_Haptic *haptic = !slotFromJoystick[i]                  ? ffbOpenNamed(slotName[i])
                         : joy && SDL_JoystickConnected(joy) ? SDL_OpenHapticFromJoystick(joy)
                                                               : NULL;
    if (haptic && hapticUsable(haptic))
    {
        log_warn("FFB: the device of controller %d (%s) plugged in again", i, slotName[i]);
        sdlJoysticks.haptics[i] = haptic;
        slotLost[i] = false;
    }
    else if (haptic)
        SDL_CloseHaptic(haptic);
}

void sdlFfbControllersChanged(bool pluggedIn)
{
    if (!wheelThread || SDL_GetAtomicInt(&ffbStopped))
        return;
    // Several plugged in together (a hub's): the wheel waits for the last one, its own controller may not be open yet
    if (SDL_HasEvent(SDL_EVENT_JOYSTICK_ADDED))
        pluggedIn = false;
    ffbDevicesLeft(); // without SDL's joystick lock: its Logitech driver waits, as it closes, for a thread that takes it
    SDL_LockJoysticks(); // before wheelLock, as the FFB thread takes them
    // The controllers' own first, as at the start: a wheel opened by its name keeps its controller from being read. So
    // nothing on an unplugging either: the wheel may be back already, its controller not open yet
    for (int i = 0; pluggedIn && i < MAX_JOYSTICKS; i++)
        if (slotLost[i] && slotFromJoystick[i])
            slotReopen(i);
    for (int i = 0; pluggedIn && i < MAX_JOYSTICKS; i++)
        if (slotLost[i] && !slotFromJoystick[i])
            slotReopen(i);
    const char *name = getConfig()->ffbDevice;
    if (!ffbHapticOwned && ffbAutomatic() != ffbHaptic)
        ffbUse(ffbAutomatic(), false);
    if (pluggedIn && !ffbHapticOwned && !sdlFfbAutomatic(name))
    {
        SDL_Haptic *haptic = ffbOpenNamed(name);
        if (haptic == ffbHaptic && haptic)
            ffbHapticOwned = true;
        else if (haptic)
        {
            log_warn("FFB: \"%s\" plugged in", name);
            ffbUse(haptic, true);
        }
    }
    SDL_UnlockJoysticks();
}

const char *sdlFfbCurrentDevice(void)
{
    return ffbHaptic ? SDL_GetHapticName(ffbHaptic) : NULL;
}

// The standalone fallback of sdlFfbInit can put the device in a slot whose controller has none: only a controller with
// force feedback of its own counts
int sdlFfbJoystick(void)
{
    for (int i = 0; ffbHaptic && i < MAX_JOYSTICKS; i++)
    {
        SDL_Joystick *joy = sdlJoysticks.controllers[i] ? SDL_GetGamepadJoystick(sdlJoysticks.controllers[i]) : sdlJoysticks.joysticks[i];
        if (sdlJoysticks.haptics[i] == ffbHaptic && joy && SDL_IsJoystickHaptic(joy))
            return i;
    }
    return -1;
}

int sdlFfbDevices(char names[][FFB_DEVICE_NAME], int max)
{
    if (!SDL_WasInit(SDL_INIT_HAPTIC) && !SDL_InitSubSystem(SDL_INIT_HAPTIC))
        return 0;
    int count = 0;
    int listed = 0;
    SDL_HapticID *ids = SDL_GetHaptics(&count);
    for (int i = 0; ids && i < count && listed < max; i++)
    {
        const char *name = SDL_GetHapticNameForID(ids[i]);
        bool known = false;
        for (int k = 0; name && k < listed; k++)
            known = known || sdlFfbNameMatches(names[k], name);
        if (name && !known)
            SDL_strlcpy(names[listed++], name, FFB_DEVICE_NAME);
    }
    SDL_free(ids);
    return listed;
}

void sdlFfbInit(void)
{
    // --agent: no device is touched, the force feedback is only journaled; with --agent-inputs it reaches the wheel
    if (agentHidden() && agentBlocksInputs())
    {
        boardInit(false);
        return;
    }

    // SDL input mode: open haptic from already-opened joysticks
    for (int i = 0; i < sdlJoysticks.joysticksCount && i < MAX_JOYSTICKS; ++i)
    {
        SDL_Joystick *joy = NULL;

        if (sdlJoysticks.controllers[i])
            joy = SDL_GetGamepadJoystick(sdlJoysticks.controllers[i]);
        else if (sdlJoysticks.joysticks[i])
            joy = sdlJoysticks.joysticks[i];

        if (!joy)
            continue;

        if (!SDL_IsJoystickHaptic(joy))
            continue;

        sdlJoysticks.haptics[i] = SDL_OpenHapticFromJoystick(joy);
        if (sdlJoysticks.haptics[i])
        {
            if (hapticUsable(sdlJoysticks.haptics[i]))
            {
                log_warn("FFB: Haptic opened from joystick %d (%s)", i, SDL_GetJoystickName(joy));
                slotFromJoystick[i] = true;
            }
            else
            {
                log_warn("FFB: Joystick %d has no LEFTRIGHT or CONSTANT support, skipping", i);
                SDL_CloseHaptic(sdlJoysticks.haptics[i]);
                sdlJoysticks.haptics[i] = NULL;
            }
        }
    }

    // EVDEV input mode: fall back to standalone haptic devices
    if (!sdlJoysticks.haptics[0])
    {
        int num_haptics;
        SDL_HapticID *haptics = SDL_GetHaptics(&num_haptics);
        if (haptics)
        {
            for (int i = 0; i < num_haptics && i < MAX_JOYSTICKS; ++i)
            {
                if (sdlJoysticks.haptics[i])
                    continue;

                sdlJoysticks.haptics[i] = SDL_OpenHaptic(haptics[i]);
                if (sdlJoysticks.haptics[i])
                {
                    if (hapticUsable(sdlJoysticks.haptics[i]))
                    {
                        log_warn("FFB: Standalone haptic %d: %s", i, SDL_GetHapticNameForID(haptics[i]));
                    }
                    else
                    {
                        log_warn("FFB: Standalone haptic %d has no LEFTRIGHT or CONSTANT support, skipping", i);
                        SDL_CloseHaptic(sdlJoysticks.haptics[i]);
                        sdlJoysticks.haptics[i] = NULL;
                    }
                }
            }
            SDL_free(haptics);
        }
    }

    boardInit(true);
    bool owned;
    SDL_Haptic *haptic = ffbOpen(getConfig()->ffbDevice, &owned);
    ffbUse(haptic, owned);
    if (!ffbHaptic)
        log_warn("FFB: No haptic device found");
}

void sdlFfbRumble(float left, float right, int duration_ms)
{
    if (!wheelLock || SDL_GetAtomicInt(&ffbStopped))
        return;
    SDL_LockMutex(wheelLock);
    if (ffbHaptic && !wheelMode) // a wheel plays the drive board's effects only, from the FFB thread
    {
        SDL_HapticEffect effect;
        memset(&effect, 0, sizeof(effect));
        effect.type = SDL_HAPTIC_LEFTRIGHT;
        effect.leftright.length = duration_ms;
        effect.leftright.large_magnitude = (Uint16)(left * 0xFFFF);
        effect.leftright.small_magnitude = (Uint16)(right * 0xFFFF);
        if (effect_id >= 0)
            SDL_DestroyHapticEffect(ffbHaptic, effect_id);
        effect_id = SDL_CreateHapticEffect(ffbHaptic, &effect);
        SDL_RunHapticEffect(ffbHaptic, effect_id, 1);
    }
    SDL_UnlockMutex(wheelLock);
}

// The game paused (Tab): no force on the wheel until it runs again, then the board's state as it was
void sdlFfbPause(int paused)
{
    if (!wheelThread)
        return;
    SDL_LockMutex(boardLock);
    wheelPaused = paused != 0;
    board.dirty = true;
    SDL_SignalCondition(boardChanged);
    SDL_UnlockMutex(boardLock);
}

void sdlFfbGameAlive(void)
{
    Uint32 now = (Uint32)SDL_GetTicks();
    SDL_SetAtomicInt(&gameAlive, (int)(now ? now : 1));
}

// A lock taken within ms milliseconds, false when it was not: the end of a game never waits for long
static bool lockWithin(SDL_Mutex *lock, int ms)
{
    for (int waited = 0; !SDL_TryLockMutex(lock); waited++)
    {
        if (waited >= ms)
            return false;
        SDL_Delay(1);
    }
    return true;
}

// The effects are infinite (SDL_HAPTIC_INFINITY): left as they are when the process goes, the device's driver may keep
// the last force. Stopped here, the device closed, and the FFB thread told to leave; it then finds no device.
void sdlFfbStop(void)
{
    if (SDL_SetAtomicInt(&ffbStopped, 1))
        return;
    if (boardLock && lockWithin(boardLock, 100))
    {
        wheelQuit = true;
        SDL_SignalCondition(boardChanged);
        SDL_UnlockMutex(boardLock);
    }
    if (!wheelLock)
        return;
    if (!lockWithin(wheelLock, 300))
    {
        log_warn("FFB: the device still busy after 300 ms: its effects left to its driver");
        return;
    }
    if (ffbHaptic)
    {
        SDL_StopHapticEffects(ffbHaptic);
        if (wheelMode)
            wheelDestroy(ffbHaptic);
        else if (effect_id >= 0)
            SDL_DestroyHapticEffect(ffbHaptic, effect_id);
        log_warn("FFB: the effects stopped on %s (the game ends)", SDL_GetHapticName(ffbHaptic));
        if (ffbHapticOwned)
            SDL_CloseHaptic(ffbHaptic);
    }
    ffbHaptic = NULL;
    ffbHapticOwned = false;
    wheelMode = false;
    effect_id = -1;
    SDL_UnlockMutex(wheelLock);
}

void ffbStopAtExit(void)
{
    sdlFfbStop();
    netOutputsEnable(false); // the server only: Winsock stays for the game, which may still run a moment
}

void sdlFfbShutdown(void)
{
    if (wheelThread)
    {
        SDL_LockMutex(boardLock);
        wheelQuit = true;
        SDL_SignalCondition(boardChanged);
        SDL_UnlockMutex(boardLock);
        SDL_WaitThread(wheelThread, NULL);
        wheelThread = NULL;
    }
    if (wheelLock)
        ffbUse(NULL, false);
    if (sdlJoysticks.haptics[0])
    {
        SDL_CloseHaptic(sdlJoysticks.haptics[0]);
        sdlJoysticks.haptics[0] = NULL;
    }
}

void sdlFfbDriveboard(const unsigned char *buffer, size_t count)
{

    // printf("FFB driveboard: count=%zu, data:", count);
    // for (size_t i = 0; i < count; ++i) {
    //     printf(" 0x%02x", buffer[i]);
    // }
    // printf("\n");

    // The board follows every frame, so a wheel chosen later plays its state; a gamepad rumbles the frames below
    if (boardLock)
    {
        sdlFfbWheelDriveboard(buffer);
        if (wheelMode || agentBoard)
            return;
    }

    switch (buffer[0])
    {
        case 0x80:
        { // power
            if (buffer[2] == 0x01)
            {
                log_info("0x80 command: Triggering full-power rumble\n");
                // ffb_rumble(1.0f, 1.0f, 500);
            }
            break;
        }
        case 0x85:
        { // Rumble/vibrate
            // uint8_t speed = buffer[1];
            uint8_t power = buffer[2];

            float force = (float)power / 63.0f; // Map power 1-63 to 0.0-1.0

            int duration = 100;
            log_info("Triggering rumble: force=%.2f, duration=%dms\n", force, duration);
            sdlFfbRumble(force, force, duration);
            break;
        }
        case 0x84:
        { // Movement command
            uint8_t direction = buffer[1];
            uint8_t value = buffer[2];

            float left = 0.0f, right = 0.0f;
            int duration = 100; // ms

            if (direction == 0x00)
            { // right - value from 0x7F (min) to 0x01 (max)

                right = (127.0f - (float)value) / 127.0f;
            }
            else if (direction == 0x01)
            { // left  - value goes from 0x00 (min) to 0x7F (max)

                left = (float)value / 127.0f;
            }

            log_info("Triggering movement rumble: left=%.2f, right=%.2f, duration=%dms\n", left, right, duration);
            sdlFfbRumble(left, right, duration);
            break;
        }
        case 0x86: // Friction
            log_info("Friction:");
            printf(" Power: %d", buffer[1]);
            printf(" / Percentage: %d\n", buffer[2]);
            break;
        case 0x8:
            break;
        case 0x87: // move and set target point
            printf("Move and set target point\n");
            break;
        case 0x88: // move to current target point
            printf("Move to current target point\n");
            break;
        case 0x8B: // centering strength
            printf("Centering strength:");
            printf(" param1: %d", buffer[1]);
            printf(" / param2: %d\n", buffer[2]);
            break;
        case 0xFB:
        { // Playback sud package

            uint8_t effect = buffer[2];
            printf("Outrun FFB 0xFB effect: 0x%02x\n", effect);

            if (effect == 0x02)
            {
                sdlFfbRumble(1.0f, 1.0f, 120);
            }
            else if (effect == 0x10 || effect == 0x0B || effect == 0x04)
            {
                sdlFfbRumble(0.0f, 1.0f, 120);
            }
            else if (effect == 0x00 || effect == 0x1B || effect == 0x14)
            {
                sdlFfbRumble(1.0f, 0.0f, 120);
            }
            break;
        }
        default:
            break;
    }
}

void ffb_output(const unsigned char *buffer, size_t count)
{
    /*     printf("FFB output: count=%zu, data:", count);
        for (size_t i = 0; i < count; ++i)
            printf(" 0x%02x", buffer[i]);
        printf("\n"); */

    if (count > 0)
    {
        if (buffer[0] & 0x40)
        {
            // printf("GPO: ABC Vibration triggered (bit 6 set)\n");
            // sdlFfbRumble(1.0f, 1.0f, 120);
        }
    }
}