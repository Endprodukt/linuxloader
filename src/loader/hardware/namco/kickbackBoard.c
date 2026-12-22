// Namco's Kickback wheel board (Dead Heat, Dead Heat Riders, Maximum Heat 3D, Maximum Tune 3): its motor played on the
// PC's wheel, and on the network outputs the frames the game's clKickback::exec sends it on the cabinet, untranslated,
// as RawKickback.
//
// The frame, 10 bytes at 9600 bauds: FF FF, the centre on 10 bits (low byte, then the high bits), the spring 0..127,
// 00, the viscosity 0..127, 00, the reflect (a torque) -127..127 as a signed byte, 00. The board answers each frame
// with its wheel's position, and the game sends the next one on that answer: a frame every two vertical blanks. The
// game moves the centre towards where it aims by 96 at most a frame, from 511, the centre the board reports at power
// on. Torque type 2, a cabinet with its motor, sends the spring and reflect as the game sets them.
//
// The board's power-on fade (a second from nothing to the full force, and back at power off) is not reproduced: the
// loader skips the board's exchanges, so the game's ramp does not run.

#include <SDL3/SDL_timer.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "kickbackBoard.h"
#include "../lindbergh/forceFeedback.h"
#include "../lindbergh/netOutputs.h"
#include "../../agent/agent.h"

#define CENTRE 511
#define CENTRE_MAX 1023
#define CENTRE_STEP 96
#define FRAME_SIZE 10
#define RAW_NAME "RawKickback"
#define FRAME_MS 30 // two vertical blanks, less their jitter: the game's service may run more than once a frame

typedef struct
{
    int centre, spring, viscosity, reflect;
} Board;

static Board board = {CENTRE, 0, 0, 0}; // under the force feedback's lock (sdlFfbBoardUpdate)
static int centre = CENTRE;             // the game's, on its thread
static Uint64 sentAt = 0;

static void boardEffects(uint64_t now, FfbBoardEffects *effects)
{
    (void)now;
    effects->constant = (float)board.reflect / 127.0f;
    effects->springStrength = (float)board.spring / 127.0f;
    effects->springCentre = -(float)(board.centre - CENTRE) / (float)CENTRE * (2.0f / 3.0f); // as the servo board's 87
    effects->damperStrength = (float)board.viscosity / 127.0f;
}

static bool boardSet(void *data)
{
    const Board *next = (const Board *)data;
    bool changed = memcmp(next, &board, sizeof(board)) != 0;
    board = *next;
    return changed;
}

static void frameBytes(const Board *b, uint8_t frame[FRAME_SIZE])
{
    memset(frame, 0, FRAME_SIZE);
    frame[0] = frame[1] = 0xFF;
    frame[2] = (uint8_t)(b->centre & 0xFF);
    frame[3] = (uint8_t)((b->centre >> 8) & 0x3F);
    frame[4] = (uint8_t)b->spring;
    frame[6] = (uint8_t)b->viscosity;
    frame[8] = (uint8_t)(int8_t)b->reflect;
}

void kickbackBoardInstall(void)
{
    Board rest = {CENTRE, 0, 0, 0};
    uint8_t frame[FRAME_SIZE];
    frameBytes(&rest, frame);
    board = rest;
    centre = CENTRE;
    sentAt = 0;
    sdlFfbBoard(boardEffects);
    netOutputsBoardRest(RAW_NAME, frame, sizeof(frame));
}

void kickbackBoardExec(int spring, int viscosity, int reflect, int offset)
{
    Uint64 now = SDL_GetTicks();
    if (sentAt && now - sentAt < FRAME_MS)
        return; // waiting for the board's answer
    sentAt = now;
    int target = CENTRE + offset;
    target = target < 0 ? 0 : target > CENTRE_MAX ? CENTRE_MAX : target;
    int step = target - centre;
    step = step < -CENTRE_STEP ? -CENTRE_STEP : step > CENTRE_STEP ? CENTRE_STEP : step;
    centre += step;
    Board next = {centre, spring & 0x7F, viscosity & 0x7F, reflect < -127 ? -127 : reflect > 127 ? 127 : reflect};
    uint8_t frame[FRAME_SIZE];
    frameBytes(&next, frame);
    netOutputsBoard(RAW_NAME, frame, sizeof(frame));
    agentBoardMessage(frame, sizeof(frame));
    sdlFfbBoardUpdate(boardSet, &next);
}
