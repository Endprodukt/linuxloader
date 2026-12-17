#ifndef CRUISN_BLAST_FFB_H
#define CRUISN_BLAST_FFB_H

#include <stdbool.h>
#include <stdint.h>

// Cruis'n Blast's physics force feedback ([Game.<short name>] FFB_PHYSICS): effects worked out from the player's
// car, played on top of the game's own force feedback (Wheel_Set's torque, unchanged).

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
} CruisnBlastFfbEffects;

// FFB_PHYSICS is on and the game is Cruis'n Blast 1.25, whose addresses this reads
bool cruisnBlastFfbActive(void);
// The game's functions it reads the car with, and its objects knocked over hooked, once the game is loaded
void cruisnBlastFfbInstall(void);
// From Wheel_Set, on the game's thread, each frame: the car read (in a race only). The game's own force is left as it is
void cruisnBlastFfbSample(bool inRace);
// The share of the game's menu centring the wheel gets: 0.25 (at its full strength the wheel is hard to turn), more
// with FFB_PHYSICS (FFB_PHYSICS_MENU)
float cruisnBlastFfbMenuScale(void);
// The effects at nowMs; called at about 100 Hz by one thread at a time
void cruisnBlastFfbEffects(uint64_t nowMs, CruisnBlastFfbEffects *out);

#endif
