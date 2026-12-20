#ifndef HUMMER_FFB_H
#define HUMMER_FFB_H

#include <stdbool.h>
#include <stdint.h>

// Hummer Extreme's physics force feedback ([Game.<short name>] FFB_PHYSICS): in a race and in the menus the wheel's
// effects are worked out from the player's car and the menus' choice, instead of the drive board's frames.

// The wheel's effects, as the board model's: constant + to the left, the spring's centre -1 (the axis' left end) to 1,
// strengths 0..1 before FFB_STRENGTH
typedef struct
{
    float constant;
    float springStrength;
    float springSaturation;
    float springCentre;
    float damperStrength;
    float sineStrength;
    int sinePeriodMs;
} HummerFfbEffects;

// FFB_PHYSICS is on and the game is Hummer Extreme, whose car this reads
bool hummerFfbActive(void);
// The race, the contacts and the menus hooked, once the game is loaded
void hummerFfbInstall(void);
// The effects at nowMs; called at about 100 Hz by one thread at a time. False in the test menu and until the first
// play: the board's own effects then
bool hummerFfbEffects(uint64_t nowMs, HummerFfbEffects *out);

#endif
