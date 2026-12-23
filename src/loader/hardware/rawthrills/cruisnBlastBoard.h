#pragma once

#include <stdbool.h>
#include <stdint.h>

// Cruis'n Blast's wheel driver board (cruisnBlastBoard.c)
void cruisnBlastBoardInstall(void);
// The byte Wheel_Set(x) latches into the board
uint8_t cruisnBlastBoardByte(float x);
// Wheel_EnablePWM (true) and Wheel_DisablePWM
void cruisnBlastBoardDrive(bool on);
// Wheel_Set: sent, the game's byte (RawCruisnBlast); played, the force the wheel plays, the loader's own in the menus
void cruisnBlastBoardMotor(uint8_t sent, float played);
