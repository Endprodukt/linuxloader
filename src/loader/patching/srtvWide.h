#pragma once

// SEGA Race TV drawn wider than its 4:3, [Game.srtv] WIDE_SCREEN (srtvWide.c)
int srtvWideActive(void);
void srtvWidescreen(void);
// At the frame's end, before it is shown: black bars over the sides of what is not the race (srtvWide.c)
void srtvWideFrameEnd(void);
