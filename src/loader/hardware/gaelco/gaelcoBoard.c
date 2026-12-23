// Gaelco's interface board as the wheel's board (Ring Riders, Tokyo Cop, Championship Tuning Race): its motor and
// vibrator, as the games drive them, played on the PC's wheel; and on the network outputs, the games' own commands to
// it, untranslated, as RawGaelco.
//
// The motor is the two sides of one drive, each 0 to 255 and never both above 0: outputs 4 and 5 of the newer
// interface (command 9, "write output"), ports 0x44 and 0x45 of Tokyo Cop's older one. The games write both every
// frame, the side not pushing at 0. The vibrator is output 6, Ring Riders also writing its value to output 7.
// Championship Tuning Race also sends commands 0x10 to 0x13, its wheel's timers (0x12 in the menus, after which it
// leaves the motor alone): kept for RawGaelco only.
//
// RawGaelco, one record per write, in the games' order: command 9 or 0x10 to 0x13 as the command, then its first two
// parameters' low bytes (09 04 xx, 09 05 xx...); Tokyo Cop's ports as the port, then the value (44 xx, 45 xx). The
// boards' own wire is behind Gaelco's kernel driver, which the games do not ship.

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "gaelcoBoard.h"
#include "../lindbergh/forceFeedback.h"
#include "../lindbergh/netOutputs.h"
#include "../../agent/agent.h"

#define OUTPUT_MOTOR_A 4 // pushes the wheel to the right (the side the cabinets were checked with)
#define OUTPUT_MOTOR_B 5 // to the left
#define OUTPUT_VIBRATOR 6
#define OUTPUT_VIBRATOR_2 7
#define PORT_MOTOR_A 0x44
#define PORT_MOTOR_B 0x45
#define COMMAND_WRITE_OUTPUT 9
#define RAW_NAME "RawGaelco"
// The vibrator's motor turns at a speed of its own; the wheel's sine stands for it
#define VIBRATOR_PERIOD_MS 125

typedef struct
{
    int motorA, motorB, vibrator;
} Board;

static Board board; // under the force feedback's lock (sdlFfbBoardUpdate)

static void boardEffects(uint64_t now, FfbBoardEffects *effects)
{
    (void)now;
    effects->constant = (float)(board.motorB - board.motorA) / 255.0f;
    effects->sineStrength = (float)board.vibrator / 510.0f; // half the wheel's: a shaker, not the motor
    effects->sinePeriodMs = VIBRATOR_PERIOD_MS;
}

typedef struct
{
    int *field;
    int value;
} Change;

static bool boardChange(void *data)
{
    const Change *change = (const Change *)data;
    if (*change->field == change->value)
        return false;
    *change->field = change->value;
    return true;
}

static void raw(const uint8_t *bytes, size_t count)
{
    netOutputsBoard(RAW_NAME, bytes, count);
    agentBoardMessage(bytes, count);
}

static void set(int *field, int value)
{
    Change change = {field, value & 0xFF};
    sdlFfbBoardUpdate(boardChange, &change);
}

void gaelcoBoardInstall(bool ports)
{
    static const uint8_t restOutputs[] = {COMMAND_WRITE_OUTPUT, OUTPUT_MOTOR_A, 0, COMMAND_WRITE_OUTPUT,
                                          OUTPUT_MOTOR_B, 0, COMMAND_WRITE_OUTPUT, OUTPUT_VIBRATOR, 0};
    static const uint8_t restPorts[] = {PORT_MOTOR_A, 0, PORT_MOTOR_B, 0};
    memset(&board, 0, sizeof(board));
    sdlFfbBoard(boardEffects);
    if (ports)
        netOutputsBoardRest(RAW_NAME, restPorts, sizeof(restPorts));
    else
        netOutputsBoardRest(RAW_NAME, restOutputs, sizeof(restOutputs));
}

void gaelcoBoardOutput(int output, int value)
{
    if (output < OUTPUT_MOTOR_A || output > OUTPUT_VIBRATOR_2)
        return;
    uint8_t record[3] = {COMMAND_WRITE_OUTPUT, (uint8_t)output, (uint8_t)value};
    raw(record, sizeof(record));
    if (output == OUTPUT_MOTOR_A)
        set(&board.motorA, value);
    else if (output == OUTPUT_MOTOR_B)
        set(&board.motorB, value);
    else if (output == OUTPUT_VIBRATOR)
        set(&board.vibrator, value);
}

void gaelcoBoardCommand(int command, const int *params)
{
    uint8_t record[3] = {(uint8_t)command, (uint8_t)(params ? params[0] : 0), (uint8_t)(params ? params[1] : 0)};
    raw(record, sizeof(record));
}

void gaelcoBoardPort(int port, int value)
{
    if (port != PORT_MOTOR_A && port != PORT_MOTOR_B)
        return;
    uint8_t record[2] = {(uint8_t)port, (uint8_t)value};
    raw(record, sizeof(record));
    set(port == PORT_MOTOR_A ? &board.motorA : &board.motorB, value);
}
