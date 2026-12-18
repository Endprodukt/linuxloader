#pragma once

// Namco's Dead Heat (US DRIVE rev. 6273) on its cabinet's boards, emulated in the game's memory: the N2 I/O board and
// the Kickback wheel board (deadHeatIo.c)
void deadHeatIoInstall(void);

// Maximum Heat 3D's 2D/3D button in the loader's switches of player 1, past the board's 16 bits: its place there,
// button 10, is gear down's on the way in (deadHeatIo.c)
#define SWITCH_2D3D (1 << 16)
