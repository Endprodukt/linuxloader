#ifndef OUTRUN_FFB_H
#define OUTRUN_FFB_H

#include <stdbool.h>
#include <stdint.h>

// OutRun 2 SP SDX Rev A's physics force feedback ([Game.<short name>] FFB_PHYSICS): the wheel's effects worked out
// from the player's car in the game's memory instead of the drive board's frames, whatever the cabinet type. The
// board model still answers the game; its forces are left out.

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
} OutrunFfbEffects;

// The game's own collision and road effects, as the board plays them (FB pages): the page and its sample now
typedef struct
{
    bool playing;
    int page;
    int level; // centred, + to the left, the board's 0..127 scale
} OutrunFfbPage;

// FFB_PHYSICS is on and the game is Rev A, whose addresses this reads
bool outrunFfbActive(void);
// A sound effect of the game's Pack1 cue sheet played (SoundPlay): the menus' clicks; from the game's thread
void outrunFfbSound(int cue);
// The effects at nowMs: the car read, the forces worked out; called at about 100 Hz by one thread at a time
void outrunFfbEffects(uint64_t nowMs, const OutrunFfbPage *page, OutrunFfbEffects *out);
// The steering as the game reads it, -1 (left) .. 1, any JVS game's (Hummer's menus too); from the effects' thread
float outrunFfbSteering(void);

#endif
