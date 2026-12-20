#ifndef SRTV_FFB_H
#define SRTV_FFB_H

#include <stdbool.h>
#include <stdint.h>

// SEGA Race TV's physics force feedback ([Game.<short name>] FFB_PHYSICS): effects worked out from the player's car,
// played on top of the game's own force feedback (its drive board's torque, unchanged).

// The effects added, as the board model's: constant + to the left, the spring's centre -1 (the axis' left end) to 1,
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
} SrtvFfbEffects;

// FFB_PHYSICS is on and the game is Race TV, whose car this reads
bool srtvFfbActive(void);
// The race's screen hooked (CGameScreenCtrl::Action, each frame of a race), once the game is loaded
void srtvFfbInstall(void);
// The effects at nowMs; called at about 100 Hz by one thread at a time
void srtvFfbEffects(uint64_t nowMs, SrtvFfbEffects *out);

#endif
