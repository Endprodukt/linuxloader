// Cruis'n Blast's wheel driver board, on the cabinet's parallel port: its motor played on the PC's wheel, and on the
// network outputs the bytes the game latches into it, untranslated, as RawCruisnBlast.
//
// Wheel_Set(x), once a frame, latches one byte into the board: the duty (|x| times 127, 0 to 127) with bit 7 set when x
// is below 0, x beyond 1 or -1 the full duty. x above 0 turns the wheel to the left. Wheel_EnablePWM and
// Wheel_DisablePWM switch the motor's drive on and off (off in the attract mode and the operator's menus): its duty is
// then not played.

#include <stdbool.h>
#include <stdint.h>

#include "cruisnBlastBoard.h"
#include "../lindbergh/forceFeedback.h"
#include "../lindbergh/netOutputs.h"
#include "../../agent/agent.h"

#define RAW_NAME "RawCruisnBlast"

typedef struct
{
    bool driving; // the PWM on
    float duty;   // -1..1, + to the left
} Board;

static Board board; // under the force feedback's lock (sdlFfbBoardUpdate)

static void boardEffects(uint64_t now, FfbBoardEffects *effects)
{
    (void)now;
    effects->constant = board.driving ? board.duty : 0.0f;
}

static bool drivingSet(void *data)
{
    bool on = *(const bool *)data, changed = on != board.driving;
    board.driving = on;
    return changed;
}

static bool dutySet(void *data)
{
    float duty = *(const float *)data;
    bool changed = duty != board.duty;
    board.duty = duty;
    return changed;
}

// The byte Wheel_Set latches
uint8_t cruisnBlastBoardByte(float x)
{
    if (x > 1.0f)
        return 0x7F;
    if (x < -1.0f)
        return 0xFF;
    uint8_t duty = (uint8_t)((int)((x < 0.0f ? -x : x) * 127.0f) & 0x7F);
    return x < 0.0f ? (uint8_t)(duty | 0x80) : duty;
}

void cruisnBlastBoardInstall(void)
{
    static const uint8_t rest[] = {0x00};
    board.driving = false;
    board.duty = 0.0f;
    sdlFfbBoard(boardEffects);
    netOutputsBoardRest(RAW_NAME, rest, sizeof(rest));
}

void cruisnBlastBoardDrive(bool on)
{
    sdlFfbBoardUpdate(drivingSet, &on);
}

void cruisnBlastBoardMotor(uint8_t sent, float played)
{
    netOutputsBoard(RAW_NAME, &sent, 1);
    agentBoardMessage(&sent, 1);
    uint8_t latched = cruisnBlastBoardByte(played);
    float duty = (float)(latched & 0x7F) / 127.0f;
    duty = latched & 0x80 ? -duty : duty;
    sdlFfbBoardUpdate(dutySet, &duty);
}
