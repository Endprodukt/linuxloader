// Network outputs, MAME style, so tools such as BackForceFeeder or MAMEHooker get lamps and drive board data
// without game-side plugins (OutputBlaster, FFB Arcade Plugin).
//
// Same protocol as the njz3 sm2-emu and Supermodel forks:
//  - TCP server (default port 8000), every client receives the same "name = value\r" lines.
//  - On connect a client gets "mame_start = <game>\r" and every known value.
//  - One UDP datagram "mame_start = <game>\rtcp = <port>\r" to 127.0.0.1:<udp port> (default 8001) at start.
//  - "mame_stop = 1\r" when the loader exits, or when the server is turned off.
// The server starts with the game when [Outputs] OUTPUTS_NETWORK is on, and is turned on and off while it runs (the
// settings' box, the agent's "menu outputs"). The values are kept either way, for the settings' list and the next start.
//
// With [Outputs] OUTPUTS_MODE = WINDOWS (Windows only) the same values go out instead as MAME's Windows version sends
// them, for the older tools that read only those (MAMEHooker...): a hidden window "MAMEOutput", the registered messages
// MAMEOutputStart/Stop broadcast at the start and the end, a tool registering (MAMEOutputRegister, its window and id)
// gets every known value and then each change as MAMEOutputUpdateState (output id, value), and an id's name with
// MAMEOutputGetIDString (WM_COPYDATA, id 0 the game's name). One or the other, never both.

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../../config/config.h"
#include "../../log/log.h"
#include "netOutputs.h"

#ifdef _WIN32
typedef SOCKET NetSocket;
#define NET_INVALID_SOCKET INVALID_SOCKET
#define netCloseSocket closesocket
#define NET_SEND_FLAGS 0
#define NET_ADDRESS_IN_USE WSAEADDRINUSE
static bool netWouldBlock(void)
{
    return WSAGetLastError() == WSAEWOULDBLOCK;
}
static int netLastError(void)
{
    return WSAGetLastError();
}
#else
typedef int NetSocket;
#define NET_INVALID_SOCKET (-1)
#define netCloseSocket close
#define NET_SEND_FLAGS MSG_NOSIGNAL
#define NET_ADDRESS_IN_USE EADDRINUSE
static bool netWouldBlock(void)
{
    return errno == EAGAIN || errno == EWOULDBLOCK;
}
static int netLastError(void)
{
    return errno;
}
#endif

#define NET_MAX_CLIENTS 8
#define NET_CLIENT_BUFFER 65536 // a client further behind than this is dropped
#define NET_STATE_SIZE 8192     // every known value's line, for a client that connects
#define NET_GPO_BYTES 4
#define NET_POLL_MS 10

typedef struct
{
    NetSocket socket;
    char out[NET_CLIENT_BUFFER];
    size_t outLen;
} NetClient;

static bool running = false; // the server listens; lines are queued only then. Changed with stateMutex held
static bool stopping = false;
static SDL_Thread *serverThread = NULL;
static SDL_Mutex *stateMutex = NULL;
static NetSocket listenSocket = NET_INVALID_SOCKET;
static NetClient clients[NET_MAX_CLIENTS];
static int clientCount = 0; // counted by the server thread, read with stateMutex held
#ifdef _WIN32
static bool winsockStarted = false;
#endif

static char gameName[64] = "lindbergh";
static int tcpPort;
static int udpPort;
static int lastError = 0; // why the last start failed, 0 when it did not
static bool windowsMode = false; // the running sender is the Windows one (OUTPUTS_MODE = WINDOWS)

// Known output values, sent to clients that connect later. Protected by stateMutex.
static uint8_t gpo[NET_GPO_BYTES];
static bool gpoKnown[NET_GPO_BYTES];
static int lastDrive = -1;
static struct
{
    const char *name;
    int value;
} outputs[NET_OUTPUTS_MAX]; // netOutputsSet's, in the order first sent
static int outputCount = 0;
static bool servoSeen = false; // servo board frames sent (netOutputsServo)
static int servoTorque = 0x80; // their last torque (84), 0x80 for none
static int servoSine = 0;      // their last sine amplitude (85), 0 for none
static const char *boardName = NULL; // another board's (netOutputsBoardRest)
static uint8_t boardRest[32];
static size_t boardRestCount = 0;
static bool boardSent = false; // bytes sent to that board since the start

// Lines produced since the server thread last ran. Protected by stateMutex.
static char *pending = NULL;
static size_t pendingLen = 0;
static size_t pendingCap = 0;

static void setNonBlocking(NetSocket s)
{
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(s, FIONBIO, &mode);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
}

static void pendingAppend(const char *text, size_t len)
{
    if (pendingLen + len > pendingCap)
    {
        size_t newCap = pendingCap ? pendingCap * 2 : 4096;
        while (newCap < pendingLen + len)
            newCap *= 2;
        char *grown = (char *)SDL_realloc(pending, newCap);
        if (!grown)
            return;
        pending = grown;
        pendingCap = newCap;
    }
    memcpy(pending + pendingLen, text, len);
    pendingLen += len;
}

static int formatLine(char *buf, size_t size, const char *name, int value)
{
    return SDL_snprintf(buf, size, "%s = %d\r", name, value);
}

static void pendingLine(const char *name, int value)
{
    char line[96];
    int len = formatLine(line, sizeof(line), name, value);
    if (len > 0)
        pendingAppend(line, (size_t)len);
}

static void gpoNames(int byteIndex, char *rawName, size_t rawSize)
{
    if (byteIndex == 0)
        SDL_snprintf(rawName, rawSize, "RawLamps");
    else
        SDL_snprintf(rawName, rawSize, "RawLamps%d", byteIndex);
}

// JVS output n (1-based) is bit (7 - (n - 1) % 8) of byte (n - 1) / 8; lamp names are 0-based like MAME's
static void lampName(int byteIndex, int bit, char *name, size_t size)
{
    SDL_snprintf(name, size, "lamp%d", byteIndex * 8 + (7 - bit));
}

// The lamps known, also sent under their names: Supermodel's for those it has (LampStart, LampView1, LampLeader, which
// BackForceFeeder's scripts place where a Model 2/3 cabinet has them), then the same name for the same use in every
// game (LampBoost for the nitro too). RawLamps and lampN stay the outputs as they are (a cabinet wired as the
// original), a mapping made on them is kept. Read in the games' output tests, but for the notes below
// LampLeader: either driver's
static const NetNamedLamp outrunLamps[] = {
    {"LampStart", {0, -1}},   {"LampView1", {4, -1}},   {"LampLeader", {2, 5}},
    {"LampDriverL", {2, -1}}, {"LampDriverR", {5, -1}},
};
// The drivers' read in clMenuLED::setLampBit
static const NetNamedLamp hummerLamps[] = {
    {"LampStart", {0, -1}},   {"LampView1", {4, -1}}, {"LampBoost", {3, -1}},
    {"LampHead", {1, -1}},    {"LampLeader", {2, 5}}, {"LampDriverL", {2, -1}},
    {"LampDriverR", {5, -1}},
};
static const NetNamedLamp raceTvLamps[] = {
    {"LampStart", {0, -1}}, {"LampView1", {4, -1}}, {"LampBoost", {3, -1}}, {"LampRed1", {7, -1}},
    {"LampRed2", {9, -1}},  {"LampBlue1", {6, -1}}, {"LampBlue2", {8, -1}},
};
static const NetNamedLamp rTunedLamps[] = {
    {"LampStart", {0, -1}},      {"LampView1", {4, -1}},        {"LampBoostRed", {3, -1}},    {"LampBoostGreen", {1, -1}},
    {"LampBoostBlue", {2, -1}},  {"LampSideRed", {10, -1}},     {"LampSideGreen", {11, -1}},  {"LampSideBlue", {12, -1}},
    {"LampSpeakerRed", {6, -1}}, {"LampSpeakerGreen", {7, -1}}, {"LampSpeakerBlue", {8, -1}},
};
static const NetNamedLamp initialDLamps[] = {
    {"LampStart", {0, -1}}, {"LampView1", {1, -1}}, {"LampUp", {6, -1}},
    {"LampDown", {7, -1}},  {"LampLeft", {8, -1}},  {"LampRight", {9, -1}},
};
// Namco's, in the order deadHeatIo.c gives them; Nitro is LampBoost, SheetKey LampSeat, PinKey LampKeypad, Nirin's
// muffler LampTailpipe (Cruis'n Blast's name for it)
static const NetNamedLamp deadHeatLamps[] = {
    {"LampView1", {0, -1}},   {"LampBoost", {1, -1}},      {"LampKeypad", {2, -1}},     {"LampSeat", {3, -1}},
    {"LampRingTop", {4, -1}}, {"LampRingCenter", {5, -1}}, {"LampRingBottom", {6, -1}}, {"Lamp3D", {7, -1}},
};
static const NetNamedLamp nirinLamps[] = {
    {"LampView1", {0, -1}}, {"LampTailA", {1, -1}}, {"LampTailB", {2, -1}},
    {"LampTailpipeWhite", {3, -1}}, {"LampTailpipeBlue", {4, -1}},
};
static const NetNamedLamp maximumTuneLamps[] = {
    {"LampView1", {0, -1}},
    {"LampIntrude", {1, -1}},
};
// Gaelco's, read in the games' code: Ring Riders' I/O test, its brake's (efectoManillar) and its ring's
// (enableLucesCorona); Tokyo Cop's siren button, which blinks for Start (PintaCoins); Championship Tuning Race's
// blinks at each choice (Start), the other stays lit in a race (View)
static const NetNamedLamp ringRidersLamps[] = {
    {"LampStart", {8, -1}}, {"LampView1", {13, -1}}, {"LampBrake", {12, -1}}, {"LampRing1", {7, -1}},
    {"LampRing2", {6, -1}}, {"LampRing3", {5, -1}},  {"LampRing4", {4, -1}},  {"CoinMeter", {10, -1}},
};
static const NetNamedLamp tokyoCopLamps[] = {
    {"LampStart", {8, -1}},
    {"LampCabinet1", {13, -1}},
    {"LampCabinet2", {12, -1}},
    {"CoinMeter", {10, -1}},
};
static const NetNamedLamp tuningRaceLamps[] = {
    {"LampStart", {6, -1}},
    {"LampView1", {5, -1}},
    {"CoinMeter", {7, -1}},
};
static const NetNamedLamp *namedLamps = NULL;
static int namedLampCount = 0;

// With stateMutex held: on when either of its outputs is, -1 while the game gave none of their bytes
static int namedLampValue(const NetNamedLamp *lamp)
{
    int value = -1;
    for (int i = 0; i < 2; i++)
    {
        int output = lamp->outputs[i];
        if (output < 0 || output >= NET_GPO_BYTES * 8 || !gpoKnown[output / 8])
            continue;
        int on = (gpo[output / 8] >> (7 - output % 8)) & 1;
        value = value < 0 ? on : (value | on);
    }
    return value;
}

// Appends every known value, for a client that just connected
static size_t buildState(char *buf, size_t size)
{
    size_t len = 0;
    int written = SDL_snprintf(buf, size, "mame_start = %s\r", gameName);
    if (written > 0)
        len += (size_t)written;

    for (int i = 0; i < NET_GPO_BYTES && len < size; i++)
    {
        if (!gpoKnown[i])
            continue;
        char name[32];
        gpoNames(i, name, sizeof(name));
        written = formatLine(buf + len, size - len, name, gpo[i]);
        if (written > 0)
            len += (size_t)written;
        for (int bit = 7; bit >= 0 && len < size; bit--)
        {
            lampName(i, bit, name, sizeof(name));
            written = formatLine(buf + len, size - len, name, (gpo[i] >> bit) & 1);
            if (written > 0)
                len += (size_t)written;
        }
    }
    for (int i = 0; i < namedLampCount && len < size; i++)
    {
        int value = namedLampValue(&namedLamps[i]);
        if (value < 0)
            continue;
        written = formatLine(buf + len, size - len, namedLamps[i].name, value);
        if (written > 0)
            len += (size_t)written;
    }

    for (int i = 0; i < outputCount && len < size; i++)
    {
        written = formatLine(buf + len, size - len, outputs[i].name, outputs[i].value);
        if (written > 0)
            len += (size_t)written;
    }

    if (lastDrive >= 0 && len < size)
    {
        written = formatLine(buf + len, size - len, "RawDrive", lastDrive);
        if (written > 0)
            len += (size_t)written;
    }
    return len < size ? len : size;
}

size_t netOutputsState(char *buf, size_t size)
{
    if (!stateMutex || size == 0)
        return 0;
    SDL_LockMutex(stateMutex);
    size_t len = buildState(buf, size - 1);
    SDL_UnlockMutex(stateMutex);
    buf[len] = '\0';
    return len;
}

static void closeClient(NetClient *client)
{
    if (client->socket != NET_INVALID_SOCKET)
        netCloseSocket(client->socket);
    client->socket = NET_INVALID_SOCKET;
    client->outLen = 0;
}

static void clientQueue(NetClient *client, const char *data, size_t len)
{
    if (client->socket == NET_INVALID_SOCKET)
        return;
    if (client->outLen + len > NET_CLIENT_BUFFER)
    {
        log_warn("Network outputs: client too slow, dropping it");
        closeClient(client);
        return;
    }
    memcpy(client->out + client->outLen, data, len);
    client->outLen += len;
}

static void clientFlush(NetClient *client)
{
    while (client->socket != NET_INVALID_SOCKET && client->outLen > 0)
    {
        int sent = send(client->socket, client->out, (int)client->outLen, NET_SEND_FLAGS);
        if (sent > 0)
        {
            memmove(client->out, client->out + sent, client->outLen - (size_t)sent);
            client->outLen -= (size_t)sent;
        }
        else
        {
            if (sent < 0 && netWouldBlock())
                return;
            closeClient(client);
        }
    }
}

// Nothing is read from clients yet: drain what they send and notice disconnections
static void clientDrain(NetClient *client)
{
    char buf[256];
    while (client->socket != NET_INVALID_SOCKET)
    {
        int got = recv(client->socket, buf, sizeof(buf), 0);
        if (got > 0)
            continue;
        if (got < 0 && netWouldBlock())
            return;
        closeClient(client);
    }
}

static void acceptClients(void)
{
    for (;;)
    {
        NetSocket s = accept(listenSocket, NULL, NULL);
        if (s == NET_INVALID_SOCKET)
            return;

        NetClient *client = NULL;
        for (int i = 0; i < NET_MAX_CLIENTS; i++)
        {
            if (clients[i].socket == NET_INVALID_SOCKET)
            {
                client = &clients[i];
                break;
            }
        }
        if (!client)
        {
            netCloseSocket(s);
            continue;
        }

        setNonBlocking(s);
        int noDelay = 1;
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&noDelay, sizeof(noDelay));
        client->socket = s;
        client->outLen = 0;

        char state[NET_STATE_SIZE];
        SDL_LockMutex(stateMutex);
        size_t len = buildState(state, sizeof(state));
        SDL_UnlockMutex(stateMutex);
        clientQueue(client, state, len);
        log_info("Network outputs: client connected");
    }
}

// The lines produced since last time, into *batch (grown as needed); *stop when the sender is to end after them
static size_t takePending(char **batch, size_t *batchCap, bool *stop)
{
    SDL_LockMutex(stateMutex);
    *stop = stopping;
    size_t batchLen = pendingLen;
    if (batchLen > *batchCap)
    {
        char *grown = (char *)SDL_realloc(*batch, batchLen);
        if (grown)
        {
            *batch = grown;
            *batchCap = batchLen;
        }
        else
            batchLen = 0;
    }
    if (batchLen)
        memcpy(*batch, pending, batchLen);
    pendingLen = 0;
    SDL_UnlockMutex(stateMutex);
    return batchLen;
}

static int SDLCALL serverThreadMain(void *data)
{
    (void)data;
    char *batch = NULL;
    size_t batchCap = 0;

    for (;;)
    {
        acceptClients();

        bool stop;
        size_t batchLen = takePending(&batch, &batchCap, &stop);

        int connected = 0;
        for (int i = 0; i < NET_MAX_CLIENTS; i++)
        {
            if (batchLen)
                clientQueue(&clients[i], batch, batchLen);
            clientFlush(&clients[i]);
            clientDrain(&clients[i]);
            connected += clients[i].socket != NET_INVALID_SOCKET;
        }
        SDL_LockMutex(stateMutex);
        clientCount = connected;
        SDL_UnlockMutex(stateMutex);

        if (stop)
            break;
        SDL_Delay(NET_POLL_MS);
    }

    SDL_free(batch);
    return 0;
}

static void announceStart(void)
{
    if (udpPort <= 0)
        return;
    NetSocket s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == NET_INVALID_SOCKET)
        return;
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)udpPort);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    char message[128];
    int len = SDL_snprintf(message, sizeof(message), "mame_start = %s\rtcp = %d\r", gameName, tcpPort);
    if (len > 0)
        sendto(s, message, len, 0, (const struct sockaddr *)&addr, sizeof(addr));
    netCloseSocket(s);
}

#ifdef _WIN32
// MAME's Windows outputs (src/osd/windows/output.cpp): only the window's thread touches what follows
#define WIN_OUTPUT_WINDOW "MAMEOutput"
#define WIN_COPYDATA_ID_STRING 1
#define WIN_NAME_MAX 32

typedef struct
{
    HWND hwnd;
    LPARAM id;
} WinClient;

static UINT omStart, omStop, omUpdateState, omRegister, omUnregister, omGetIdString;
static HWND outputWindow = NULL;
static SDL_Semaphore *windowReady = NULL; // the window made (or not), for the start
static WinClient winClients[NET_MAX_CLIENTS];
static int winClientCount = 0;
static char (*winNames)[WIN_NAME_MAX] = NULL; // an output's id is its index + 1, given in the order first sent
static int winNameCount = 0;
static int winNameCapacity = 0;

static int winNameId(const char *name)
{
    for (int i = 0; i < winNameCount; i++)
        if (strcmp(winNames[i], name) == 0)
            return i + 1;
    if (winNameCount == winNameCapacity)
    {
        int capacity = winNameCapacity ? winNameCapacity * 2 : 64;
        char(*grown)[WIN_NAME_MAX] = SDL_realloc(winNames, (size_t)capacity * WIN_NAME_MAX);
        if (!grown)
            return 0;
        winNames = grown;
        winNameCapacity = capacity;
    }
    SDL_strlcpy(winNames[winNameCount], name, WIN_NAME_MAX);
    return ++winNameCount;
}

// The clients whose window is gone without unregistering (a tool closed or crashed): their slots freed
static void winDropGone(void)
{
    for (int i = 0; i < winClientCount;)
    {
        if (IsWindow(winClients[i].hwnd))
            i++;
        else
        {
            winClients[i] = winClients[--winClientCount];
            log_info("Windows outputs: client gone");
        }
    }
}

// Lines "name = value\r" as MAMEOutputUpdateState, to one client or (only NULL) to all; mame_start and mame_stop are
// the window's broadcasts instead
static void winSendLines(const char *lines, size_t len, HWND only)
{
    if (!only)
        winDropGone();
    size_t start = 0;
    while (start < len)
    {
        size_t end = start;
        while (end < len && lines[end] != '\r')
            end++;
        char line[96];
        size_t lineLen = end - start < sizeof(line) - 1 ? end - start : sizeof(line) - 1;
        memcpy(line, lines + start, lineLen);
        line[lineLen] = '\0';
        start = end + 1;

        char *equals = strstr(line, " = ");
        if (!equals)
            continue;
        *equals = '\0';
        if (strcmp(line, "mame_start") == 0 || strcmp(line, "mame_stop") == 0)
            continue;
        int id = winNameId(line);
        LPARAM value = (LPARAM)SDL_atoi(equals + 3);
        if (id == 0)
            continue;
        if (only)
            PostMessageA(only, omUpdateState, (WPARAM)id, value);
        else
            for (int i = 0; i < winClientCount; i++)
                PostMessageA(winClients[i].hwnd, omUpdateState, (WPARAM)id, value);
    }
}

static void winSendIdString(HWND to, LPARAM id)
{
    const char *name = id == 0 ? gameName : (id > 0 && id <= winNameCount ? winNames[id - 1] : "");
    struct
    {
        UINT32 id;
        char string[WIN_NAME_MAX + 64];
    } data;
    data.id = (UINT32)id;
    SDL_strlcpy(data.string, name, sizeof(data.string));
    COPYDATASTRUCT copy;
    copy.dwData = WIN_COPYDATA_ID_STRING;
    copy.cbData = (DWORD)(sizeof(UINT32) + strlen(data.string) + 1);
    copy.lpData = &data;
    // With a time limit: a client that asks and then stops reading its messages must not hold up the other clients'
    // updates and the loader's exit
    SendMessageTimeoutA(to, WM_COPYDATA, (WPARAM)outputWindow, (LPARAM)&copy, SMTO_ABORTIFHUNG, 200, NULL);
}

static LRESULT CALLBACK winOutputProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == omRegister && message != 0)
    {
        HWND client = (HWND)wparam;
        winDropGone();
        bool known = false;
        for (int i = 0; i < winClientCount; i++)
            known |= winClients[i].hwnd == client && winClients[i].id == lparam;
        if (!known && winClientCount < NET_MAX_CLIENTS)
        {
            winClients[winClientCount].hwnd = client;
            winClients[winClientCount].id = lparam;
            winClientCount++;
            log_info("Windows outputs: client registered");
        }
        char state[NET_STATE_SIZE];
        SDL_LockMutex(stateMutex);
        size_t len = buildState(state, sizeof(state));
        SDL_UnlockMutex(stateMutex);
        winSendLines(state, len, client);
        return 1;
    }
    if (message == omUnregister && message != 0)
    {
        for (int i = 0; i < winClientCount; i++)
        {
            if (winClients[i].hwnd == (HWND)wparam && winClients[i].id == lparam)
            {
                winClients[i] = winClients[--winClientCount];
                log_info("Windows outputs: client unregistered");
                break;
            }
        }
        return 1;
    }
    if (message == omGetIdString && message != 0)
    {
        winSendIdString((HWND)wparam, lparam);
        return 1;
    }
    return DefWindowProcA(hwnd, message, wparam, lparam);
}

static int SDLCALL windowThreadMain(void *data)
{
    (void)data;
    HINSTANCE instance = GetModuleHandleA(NULL);
    WNDCLASSA windowClass;
    memset(&windowClass, 0, sizeof(windowClass));
    windowClass.lpfnWndProc = winOutputProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = WIN_OUTPUT_WINDOW;
    if (!RegisterClassA(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        lastError = (int)GetLastError();
    else
    {
        outputWindow = CreateWindowExA(0, WIN_OUTPUT_WINDOW, WIN_OUTPUT_WINDOW, WS_OVERLAPPEDWINDOW, 0, 0, 1, 1, NULL,
                                       NULL, instance, NULL);
        if (!outputWindow)
            lastError = (int)GetLastError();
    }
    SDL_SignalSemaphore(windowReady);
    if (!outputWindow)
        return 0;

    winClientCount = 0;
    PostMessageA(HWND_BROADCAST, omStart, (WPARAM)outputWindow, 0);
    char *batch = NULL;
    size_t batchCap = 0;
    for (;;)
    {
        MSG message;
        while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        bool stop;
        size_t batchLen = takePending(&batch, &batchCap, &stop);
        if (batchLen)
            winSendLines(batch, batchLen, NULL);
        SDL_LockMutex(stateMutex);
        clientCount = winClientCount;
        SDL_UnlockMutex(stateMutex);
        if (stop)
            break;
        MsgWaitForMultipleObjects(0, NULL, FALSE, NET_POLL_MS, QS_ALLINPUT);
    }
    PostMessageA(HWND_BROADCAST, omStop, (WPARAM)outputWindow, 0);
    DestroyWindow(outputWindow);
    outputWindow = NULL;
    winClientCount = 0;
    SDL_free(batch);
    return 0;
}
#endif

// The Windows sender's start: its window made on a thread of its own, which runs its messages
static bool startWindows(void)
{
#ifdef _WIN32
    omStart = RegisterWindowMessageA("MAMEOutputStart");
    omStop = RegisterWindowMessageA("MAMEOutputStop");
    omUpdateState = RegisterWindowMessageA("MAMEOutputUpdateState");
    omRegister = RegisterWindowMessageA("MAMEOutputRegister");
    omUnregister = RegisterWindowMessageA("MAMEOutputUnregister");
    omGetIdString = RegisterWindowMessageA("MAMEOutputGetIDString");
    if (!windowReady)
        windowReady = SDL_CreateSemaphore(0);
    lastError = 0;

    SDL_LockMutex(stateMutex);
    pendingLen = 0; // the clients get the known values when they register
    clientCount = 0;
    stopping = false;
    running = true;
    SDL_UnlockMutex(stateMutex);
    serverThread = windowReady ? SDL_CreateThread(windowThreadMain, "WinOutputs", NULL) : NULL;
    if (serverThread)
        SDL_WaitSemaphore(windowReady);
    if (!serverThread || !outputWindow)
    {
        log_error("Windows outputs: cannot make the MAMEOutput window (error %d)", lastError);
        SDL_LockMutex(stateMutex);
        stopping = true;
        running = false;
        SDL_UnlockMutex(stateMutex);
        if (serverThread)
            SDL_WaitThread(serverThread, NULL);
        serverThread = NULL;
        if (!lastError)
            lastError = -1;
        return false;
    }
    log_warn("Windows outputs: window MAMEOutput (game \"%s\")", gameName);
    return true;
#else
    log_warn("Windows outputs (OUTPUTS_MODE = WINDOWS) exist only in the Windows version: no outputs sent");
    lastError = -1;
    return false;
#endif
}

// The server's start: the ports read again from the settings, which the settings window may have changed
static bool startServer(void)
{
    EmulatorConfig *config = getConfig();
    windowsMode = config->outputsMode == OUTPUTS_MODE_WINDOWS;
    if (windowsMode)
        return startWindows();
    tcpPort = config->outputsNetworkPort;
    udpPort = config->outputsNetworkUdpPort;
    lastError = 0;

#ifdef _WIN32
    if (!winsockStarted)
    {
        WSADATA wsaData;
        int error = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (error != 0)
        {
            log_error("Network outputs: WSAStartup failed");
            lastError = error;
            return false;
        }
        winsockStarted = true;
    }
#endif

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == NET_INVALID_SOCKET)
    {
        lastError = netLastError();
        log_error("Network outputs: cannot create the TCP socket");
        return false;
    }
#ifndef _WIN32
    int reuse = 1;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)tcpPort);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(listenSocket, (const struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(listenSocket, NET_MAX_CLIENTS) != 0)
    {
        lastError = netLastError();
        log_error("Network outputs: cannot listen on TCP port %d (error %d)", tcpPort, lastError);
        netCloseSocket(listenSocket);
        listenSocket = NET_INVALID_SOCKET;
        return false;
    }
    setNonBlocking(listenSocket);

    for (int i = 0; i < NET_MAX_CLIENTS; i++)
        clients[i].socket = NET_INVALID_SOCKET;

    SDL_LockMutex(stateMutex);
    pendingLen = 0; // the clients get the known values when they connect
    clientCount = 0;
    stopping = false;
    running = true;
    SDL_UnlockMutex(stateMutex);
    serverThread = SDL_CreateThread(serverThreadMain, "NetOutputs", NULL);
    if (!serverThread)
    {
        log_error("Network outputs: cannot start the server thread");
        SDL_LockMutex(stateMutex);
        running = false;
        SDL_UnlockMutex(stateMutex);
        lastError = -1;
        netCloseSocket(listenSocket);
        listenSocket = NET_INVALID_SOCKET;
        return false;
    }

    announceStart();
    log_warn("Network outputs: listening on TCP port %d (game \"%s\")", tcpPort, gameName);
    return true;
}

// mame_stop last, then the clients and the port closed. Nothing is queued after it: running is false from then on
static void stopServer(void)
{
    if (!serverThread)
        return;

    SDL_LockMutex(stateMutex);
    // A servo board left pushing would keep pushing in the tool that drives the wheel: no torque, no sine, then the end
    if (servoSeen && running)
    {
        static const uint8_t noTorque[4] = {0x84, 0x01, 0x00, 0x05}, noSine[4] = {0x85, 0x10, 0x00, 0x15};
        if (servoTorque != 0x80)
            for (int i = 0; i < 4; i++)
                pendingLine("RawDrive", noTorque[i]);
        if (servoSine != 0)
            for (int i = 0; i < 4; i++)
                pendingLine("RawDrive", noSine[i]);
        if (servoTorque != 0x80 || servoSine != 0)
            log_warn("Network outputs: the servo board's torque and sine set to none before mame_stop");
        servoTorque = 0x80;
        servoSine = 0;
    }
    if (boardSent && boardRestCount && boardName && running)
    {
        for (size_t i = 0; i < boardRestCount; i++)
            pendingLine(boardName, boardRest[i]);
        log_warn("Network outputs: the wheel board's motor set to rest before mame_stop (%s)", boardName);
    }
    pendingAppend("mame_stop = 1\r", strlen("mame_stop = 1\r"));
    stopping = true;
    running = false;
    SDL_UnlockMutex(stateMutex);
    SDL_WaitThread(serverThread, NULL); // the thread flushes mame_stop before it ends
    serverThread = NULL;

    if (!windowsMode)
    {
        for (int i = 0; i < NET_MAX_CLIENTS; i++)
            closeClient(&clients[i]);
        netCloseSocket(listenSocket);
        listenSocket = NET_INVALID_SOCKET;
    }
    SDL_LockMutex(stateMutex);
    pendingLen = 0;
    clientCount = 0;
    SDL_UnlockMutex(stateMutex);
    log_warn(windowsMode ? "Windows outputs: stopped" : "Network outputs: stopped");
}

#define USE_LAMPS(table)                                                                                               \
    do                                                                                                                 \
    {                                                                                                                  \
        SDL_COMPILE_TIME_ASSERT(table, SDL_arraysize(table) <= NET_NAMED_LAMPS_MAX);                                   \
        namedLamps = table;                                                                                            \
        namedLampCount = (int)SDL_arraysize(table);                                                                    \
    } while (0)

static void selectNamedLamps(const EmulatorConfig *config)
{
    switch (config->crc32)
    {
        case SEGA_RACE_TV_SBPF:
            USE_LAMPS(raceTvLamps);
            return;
        case R_TUNED_SBQW:
            USE_LAMPS(rTunedLamps);
            return;
        case MAXIMUM_HEAT_3D:
            USE_LAMPS(deadHeatLamps);
            return;
        case DEAD_HEAT_US: // no 2D/3D button
            USE_LAMPS(deadHeatLamps);
            namedLampCount = 7;
            return;
        case DEAD_HEAT_RIDERS: // the others without names in the game
            USE_LAMPS(deadHeatLamps);
            namedLampCount = 2;
            return;
        case NIRIN:
            USE_LAMPS(nirinLamps);
            return;
        case WANGAN_MIDNIGHT_MT3:
        case WANGAN_MIDNIGHT_MT3DX:
            USE_LAMPS(maximumTuneLamps);
            return;
        case RING_RIDERS:
            USE_LAMPS(ringRidersLamps);
            return;
        case TOKYO_COP:
            USE_LAMPS(tokyoCopLamps);
            return;
        case GAELCO_TUNING_RACE:
            USE_LAMPS(tuningRaceLamps);
            return;
        default:
            break;
    }
    switch (config->gameGroup)
    {
        case GROUP_OUTRUN:
        case GROUP_OUTRUN_TEST:
            USE_LAMPS(outrunLamps);
            break;
        case GROUP_HUMMER:
            USE_LAMPS(hummerLamps);
            break;
        case GROUP_ID4_EXP:
        case GROUP_ID4_JAP:
        case GROUP_ID5:
            USE_LAMPS(initialDLamps);
            break;
        default:
            break;
    }
}

void netOutputsInit(void)
{
    EmulatorConfig *config = getConfig();
    if (!stateMutex)
        stateMutex = SDL_CreateMutex();
    SDL_snprintf(gameName, sizeof(gameName), "%s", config->gameShortTitle ? config->gameShortTitle : "lindbergh");
    selectNamedLamps(config);
    if (config->outputsNetwork)
        netOutputsEnable(true);
}

bool netOutputsEnable(bool on)
{
    if (!stateMutex)
        return false;
    if (!on)
    {
        stopServer();
        lastError = 0;
        return true;
    }
    return serverThread || startServer();
}

// The mutex stays: a game's thread may still write an output while the program exits
void netOutputsShutdown(void)
{
    stopServer();
#ifdef _WIN32
    if (winsockStarted)
        WSACleanup();
    winsockStarted = false;
#endif
}

void netOutputsGetStatus(NetOutputsStatus *status)
{
    SDL_LockMutex(stateMutex);
    status->running = running;
    status->clients = clientCount;
    SDL_UnlockMutex(stateMutex);
    status->windows = running || lastError ? windowsMode : getConfig()->outputsMode == OUTPUTS_MODE_WINDOWS;
    status->tcpPort = running || lastError ? tcpPort : getConfig()->outputsNetworkPort;
    status->udpPort = running ? udpPort : getConfig()->outputsNetworkUdpPort;
    status->error = lastError;
    status->portInUse = lastError == NET_ADDRESS_IN_USE;
}

// With stateMutex held: the value kept, and its lines queued when the server runs
static void gpoWrite(int byteIndex, uint8_t value)
{
    if (!gpoKnown[byteIndex] || gpo[byteIndex] != value)
    {
        uint8_t changed = gpoKnown[byteIndex] ? (uint8_t)(gpo[byteIndex] ^ value) : 0xFF;
        int before[NET_NAMED_LAMPS_MAX];
        for (int i = 0; i < namedLampCount; i++)
            before[i] = namedLampValue(&namedLamps[i]);
        gpo[byteIndex] = value;
        gpoKnown[byteIndex] = true;
        if (!running)
            return;

        char name[32];
        gpoNames(byteIndex, name, sizeof(name));
        pendingLine(name, value);
        for (int bit = 7; bit >= 0; bit--)
        {
            if (changed & (1 << bit))
            {
                lampName(byteIndex, bit, name, sizeof(name));
                pendingLine(name, (value >> bit) & 1);
            }
        }
        // After RawLamps and lampN, which a tool may also read
        for (int i = 0; i < namedLampCount; i++)
        {
            int now = namedLampValue(&namedLamps[i]);
            if (now >= 0 && now != before[i])
                pendingLine(namedLamps[i].name, now);
        }
    }
}

void netOutputsSetGpo(int byteIndex, uint8_t value)
{
    if (!stateMutex || byteIndex < 0 || byteIndex >= NET_GPO_BYTES)
        return;

    SDL_LockMutex(stateMutex);
    gpoWrite(byteIndex, value);
    SDL_UnlockMutex(stateMutex);
}

void netOutputsSetGpoBit(int output, int action)
{
    if (!stateMutex || output < 0 || output >= NET_GPO_BYTES * 8 || action < NET_GPO_CLEAR || action > NET_GPO_INVERT)
        return;

    int byteIndex = output / 8;
    uint8_t mask = (uint8_t)(0x80 >> (output % 8));
    SDL_LockMutex(stateMutex);
    uint8_t value = gpoKnown[byteIndex] ? gpo[byteIndex] : 0;
    if (action == NET_GPO_CLEAR)
        value &= (uint8_t)~mask;
    else if (action == NET_GPO_SET)
        value |= mask;
    else
        value ^= mask;
    gpoWrite(byteIndex, value);
    SDL_UnlockMutex(stateMutex);
}

int netOutputsGpo(int byteIndex)
{
    if (!stateMutex || byteIndex < 0 || byteIndex >= NET_GPO_BYTES)
        return -1;
    SDL_LockMutex(stateMutex);
    int value = gpoKnown[byteIndex] ? gpo[byteIndex] : -1;
    SDL_UnlockMutex(stateMutex);
    return value;
}

void netOutputsSet(const char *name, int value)
{
    if (!stateMutex || !name)
        return;
    SDL_LockMutex(stateMutex);
    int i = 0;
    while (i < outputCount && strcmp(outputs[i].name, name) != 0)
        i++;
    if (i == outputCount && outputCount < NET_OUTPUTS_MAX)
    {
        outputs[outputCount].name = name;
        outputs[outputCount].value = value + 1; // a change, sent below
        outputCount++;
    }
    if (i < outputCount && outputs[i].value != value)
    {
        outputs[i].value = value;
        if (running)
            pendingLine(name, value);
    }
    SDL_UnlockMutex(stateMutex);
}

int netOutputsNamed(const char **names, int *values, int max)
{
    if (!stateMutex)
        return 0;
    SDL_LockMutex(stateMutex);
    for (int i = 0; i < outputCount && i < max; i++)
    {
        names[i] = outputs[i].name;
        values[i] = outputs[i].value;
    }
    int count = outputCount;
    SDL_UnlockMutex(stateMutex);
    return count;
}

int netOutputsLastDrive(void)
{
    if (!stateMutex)
        return -1;
    SDL_LockMutex(stateMutex);
    int value = lastDrive;
    SDL_UnlockMutex(stateMutex);
    return value;
}

int netOutputsNamedLamps(NetNamedLamp *lamps, int *values, int max)
{
    if (!stateMutex)
        return 0;
    SDL_LockMutex(stateMutex);
    for (int i = 0; i < namedLampCount && i < max; i++)
    {
        lamps[i] = namedLamps[i];
        values[i] = namedLampValue(&namedLamps[i]);
    }
    int count = namedLampCount;
    SDL_UnlockMutex(stateMutex);
    return count;
}

bool netOutputsRunning(void)
{
    return running;
}

void netOutputsServo(const uint8_t frame[4])
{
    if (!stateMutex || !frame)
        return;
    netOutputsDrive(frame, 4);
    SDL_LockMutex(stateMutex);
    servoSeen = true;
    if (frame[0] == 0x84)
        servoTorque = (frame[1] & 0x7F) << 7 | (frame[2] & 0x7F);
    else if (frame[0] == 0x85)
        servoSine = frame[2] & 0x7F;
    SDL_UnlockMutex(stateMutex);
}

void netOutputsDrive(const uint8_t *bytes, size_t count)
{
    if (!stateMutex || !bytes)
        return;

    SDL_LockMutex(stateMutex);
    for (size_t i = 0; i < count; i++)
    {
        if (running)
            pendingLine("RawDrive", bytes[i]);
        lastDrive = bytes[i];
    }
    SDL_UnlockMutex(stateMutex);
}

void netOutputsBoard(const char *name, const uint8_t *bytes, size_t count)
{
    if (!stateMutex || !bytes || !name)
        return;
    SDL_LockMutex(stateMutex);
    if (running)
        for (size_t i = 0; i < count; i++)
            pendingLine(name, bytes[i]);
    boardSent = boardSent || count > 0;
    SDL_UnlockMutex(stateMutex);
}

void netOutputsBoardRest(const char *name, const uint8_t *bytes, size_t count)
{
    if (!bytes || !name)
        return;
    if (stateMutex) // the boards are installed before the server starts
        SDL_LockMutex(stateMutex);
    boardName = name;
    boardRestCount = count < sizeof(boardRest) ? count : sizeof(boardRest);
    memcpy(boardRest, bytes, boardRestCount);
    if (stateMutex)
        SDL_UnlockMutex(stateMutex);
}
