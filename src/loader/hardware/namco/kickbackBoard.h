#pragma once

// Namco's Kickback wheel board (kickbackBoard.c)
void kickbackBoardInstall(void);
// Once a vertical blank, as clKickback::exec: what the game sets (clGameInput::update), the centre as its offset
// from the middle (-511..511)
void kickbackBoardExec(int spring, int viscosity, int reflect, int offset);
