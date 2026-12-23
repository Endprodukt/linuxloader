#pragma once

#include <stdbool.h>

// Gaelco's interface board as the wheel's board (gaelcoBoard.c). ports: Tokyo Cop's older interface, its motor on
// ports 0x44 and 0x45
void gaelcoBoardInstall(bool ports);
// The game's writes: command 9's outputs 4 to 7, its wheel's commands 0x10 to 0x13, the older interface's ports
void gaelcoBoardOutput(int output, int value);
void gaelcoBoardCommand(int command, const int *params);
void gaelcoBoardPort(int port, int value);
