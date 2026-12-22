#ifndef FFB_H
#define FFB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

void sdlFfbInit(void);
void sdlFfbShutdown(void);
// The game ends: the wheel's effects stopped and destroyed, the device it opened closed, nothing opened again after;
// once, from any thread, waiting 300 ms at most for the FFB thread to leave the device
void sdlFfbStop(void);
// Every end of the game (Escape, the window closed, exit(), abort(), the agent's quit): the wheel stopped first, then
// the network outputs' torque set to none and "mame_stop" sent
void ffbStopAtExit(void);
void sdlFfbRumble(float left, float right, int duration_ms);
void sdlFfbDriveboard(const unsigned char *buffer, size_t count);

// A wheel board other than Sega's servo board (Namco's Kickback, Gaelco's interface, Raw Thrills' driver board): its
// own module works out its effects from what the game sends it, on that board's full scale. FFB_STRENGTH, FFB_GAIN,
// the effects' gains, FFB_INVERT and the wheel let go while the game is frozen are applied here, as for Sega's
typedef struct
{
    float constant;       // -1..1 of the board's torque, + pushing the wheel to the left
    float springStrength; // 0..1
    float springCentre;   // -1..1 of the wheel's half travel, + to the right (SDL's condition centre)
    float damperStrength; // 0..1
    float sineStrength;   // 0..1
    int sinePeriodMs;
} FfbBoardEffects;
// The board's effects at now, read on the FFB thread under its lock
typedef void (*FfbBoardEffectsFn)(uint64_t now, FfbBoardEffects *effects);
// The game's board, given once its I/O is installed: Sega's servo board's emulation is then left aside
void sdlFfbBoard(FfbBoardEffectsFn effects);
// A change of the board's state, made by update(data) under the FFB thread's lock (true: the state changed), then sent
// to the wheel; the board's writers may then run on several threads
void sdlFfbBoardUpdate(bool (*update)(void *data), void *data);
void sdlFfbPause(int paused);
// The game reads its events, at each picture it draws: without it for 300 ms, the wheel is let go
void sdlFfbGameAlive(void);
void sdlFfbOutput(const unsigned char *buffer, size_t count);
// The agent mode: the board model's effects now (constant, spring, damper, sine strengths, the device's -1..1; the
// spring's centre), or FFB_PHYSICS's, or the board's with Cruis'n Blast's on top
int sdlFfbAgentEffects(float effects[5]);

// [ForceFeedback] FFB_DEVICE: AUTO (or empty) for the first controller's device, else a force feedback device's name
// as SDL gives it (the DirectInput product name on Windows), matched without case and the spaces around it
#define FFB_DEVICE_NAME 128
int sdlFfbAutomatic(const char *name);
int sdlFfbNameMatches(const char *device, const char *name);
// The force feedback devices connected, by name: their count, up to max
int sdlFfbDevices(char names[][FFB_DEVICE_NAME], int max);
// The effects move to FFB_DEVICE's device now; before the game's start, nothing (the start reads FFB_DEVICE)
void sdlFfbSelect(const char *name);
// A controller unplugged, or plugged in and its inputs read again: the effects follow
void sdlFfbControllersChanged(bool pluggedIn);
// The device the effects go to, NULL for none; the controller slot whose device it is, -1 for none
const char *sdlFfbCurrentDevice(void);
int sdlFfbJoystick(void);

#ifdef __cplusplus
}
#endif

#endif