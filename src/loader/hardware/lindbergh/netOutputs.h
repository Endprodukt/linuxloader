#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// MAME-style network outputs, same protocol as the njz3 sm2-emu and Supermodel forks:
// a TCP server broadcasting "name = value\r" lines and a UDP start announcement (BackForceFeeder).
void netOutputsInit(void);
void netOutputsShutdown(void);
// The server started (the ports and OUTPUTS_MODE read again from the settings) or stopped while the game runs; false
// when it could not start (netOutputsGetStatus says why). With OUTPUTS_MODE = WINDOWS it is MAME's Windows outputs
// instead (a window and its messages, Windows only)
bool netOutputsEnable(bool on);

typedef struct
{
    bool running;   // the server listens
    int tcpPort;    // the port it listens on, or failed to open
    int udpPort;    // where its start was announced
    int clients;    // connected now
    int error;      // why the last start failed (WSAGetLastError, errno), 0 when it did not
    bool portInUse; // the error is that another program has the port
    bool windows;   // the Windows sender (OUTPUTS_MODE = WINDOWS): clients are the tools registered, no ports
} NetOutputsStatus;
void netOutputsGetStatus(NetOutputsStatus *status);

// JVS general purpose output byte (lamps), byteIndex 0 holds outputs 1-8 in bits 7..0
void netOutputsSetGpo(int byteIndex, uint8_t value);
// One output, 0 the first (lamp0, bit 7 of byte 0), cleared, set or inverted as JVS's CMD_WRITE_GPO_BIT does
#define NET_GPO_CLEAR 0
#define NET_GPO_SET 1
#define NET_GPO_INVERT 2
void netOutputsSetGpoBit(int output, int action);
// Bytes the game writes to the drive board, in order
void netOutputsDrive(const uint8_t *bytes, size_t count);
// A Sega servo board's 4-byte frame (84 torque, 85 sine...), made by the loader or written by the game to that board:
// sent as netOutputsDrive sends it, and its torque and sine kept, so that the game's end sets them to none before
// "mame_stop" (nothing is sent at the end for the bytes given to netOutputsDrive alone)
void netOutputsServo(const uint8_t frame[4]);
// The bytes a game sends another wheel board than Sega's, in order, each a "name = byte" line: a name of that board's
// own (RawKickback, RawGaelco, RawCruisnBlast), so that a client reading RawDrive as Sega's commands is not given them
void netOutputsBoard(const char *name, const uint8_t *bytes, size_t count);
// That board's bytes that leave its motor at rest (none of the game's own when it ends), sent under its name before
// "mame_stop" once the game has sent it anything
void netOutputsBoardRest(const char *name, const uint8_t *bytes, size_t count);

// For the settings' list: whether the server runs
bool netOutputsRunning(void);
// Every known output as a client gets it on connecting, "name = value\r" lines after "mame_start = GAME\r", kept
// whether the server runs or not; the length written (0 before the game's start)
size_t netOutputsState(char *buf, size_t size);
// For the settings' list: an output byte's last value, the last drive board byte, -1 if the game gave none yet (kept
// while the server does not run)
int netOutputsGpo(int byteIndex);
int netOutputsLastDrive(void);

// A lamp also sent under a name other tools read (LampStart...), for the games whose lamps are known: its JVS outputs,
// 0 the first as lampN (-1 for none), on when either is
typedef struct
{
    const char *name;
    int outputs[2];
} NetNamedLamp;
#define NET_NAMED_LAMPS_MAX 16 // the longest table's
// The game's: their count, at most max copied, each one's value now in values (-1 while the game gave none)
int netOutputsNamedLamps(NetNamedLamp *lamps, int *values, int max);

// An output of the game's own by its name alone (Cruis'n Blast's lamps, no JVS outputs behind them): sent as
// "name = value" when it changes, and to the clients that connect later. name lives as long as the program
#define NET_OUTPUTS_MAX 80
void netOutputsSet(const char *name, int value);
// For the settings' list: those sent so far, at most max copied, their values; their count
int netOutputsNamed(const char **names, int *values, int max);

#ifdef __cplusplus
}
#endif
