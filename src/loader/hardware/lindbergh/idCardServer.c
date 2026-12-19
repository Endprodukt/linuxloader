#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>
#define ID_SEP '\\'
#else
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#define ID_SEP '/'
#endif

#include <SDL3/SDL.h>

#include "idCardServer.h"
#include "nfcReader.h"
#include "../../config/config.h"
#include "../../log/log.h"

extern uint32_t gId;
extern int gGrp;
extern int idCardSize;           // patch.c: the card file's size for this game
extern bool idTwoDigitsCardCount; // patch.c: InidCard%02d.crd instead of InidCrd%03d.crd

#ifndef MSG_NOSIGNAL // Windows has no SIGPIPE
#define MSG_NOSIGNAL 0
#endif

#define ID_HTTP_TIMEOUT_MS 4000
#define ID_MAX_OPEN 8

static bool active = false;
static char host[256];
static int port = 80;
static char family[8];
static char code[32];
static char cardPath[MAX_PATH_LENGTH];
static char pendingPath[MAX_PATH_LENGTH];

static FILE *openForWrite[ID_MAX_OPEN];
static SDL_Mutex *openLock = NULL;
static SDL_Semaphore *uploadWanted = NULL;

// A real card reader (nfcReader.h): the card held to it picks the player (idCardSelectPlayer), in place of
// AIME_ACCESS_CODE; selectLock keeps a switch of player and an upload apart
static bool realReader = false;
static SDL_Mutex *selectLock = NULL;
static char baseFolder[MAX_PATH_LENGTH]; // ID_CARDFOLDER as set (or the game's folder): the players' folders go in it

// ---------------------------------------------------------------------------------------------------------------------
// A small HTTP client: ArcServer answers plain HTTP on its title port, one request per connection.

#ifdef _WIN32
typedef SOCKET idSocket;
#define ID_BAD_SOCKET INVALID_SOCKET
#define idCloseSocket closesocket
#else
typedef int idSocket;
#define ID_BAD_SOCKET (-1)
#define idCloseSocket close
#endif

static idSocket httpConnect(void)
{
    char service[16];
    snprintf(service, sizeof(service), "%d", port);
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, service, &hints, &res) != 0 || !res)
    {
        log_warn("ID card server: %s not found", host);
        return ID_BAD_SOCKET;
    }
    idSocket s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == ID_BAD_SOCKET)
    {
        freeaddrinfo(res);
        return ID_BAD_SOCKET;
    }

    // Connect with a time limit: a server that is off must not hold the game's start for long
#ifdef _WIN32
    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);
#else
    int flags = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, flags | O_NONBLOCK);
#endif
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen);
    freeaddrinfo(res);
    if (r != 0)
    {
        fd_set wr, ex;
        FD_ZERO(&wr);
        FD_ZERO(&ex);
        FD_SET(s, &wr);
        FD_SET(s, &ex);
        struct timeval tv = {ID_HTTP_TIMEOUT_MS / 1000, (ID_HTTP_TIMEOUT_MS % 1000) * 1000};
        int err = 0;
        socklen_t len = sizeof(err);
        if (select((int)s + 1, NULL, &wr, &ex, &tv) <= 0 || FD_ISSET(s, &ex) ||
            getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &len) != 0 || err != 0)
        {
            idCloseSocket(s);
            return ID_BAD_SOCKET;
        }
    }
#ifdef _WIN32
    nb = 0;
    ioctlsocket(s, FIONBIO, &nb);
    DWORD tmo = ID_HTTP_TIMEOUT_MS;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tmo, sizeof(tmo));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&tmo, sizeof(tmo));
#else
    fcntl(s, F_SETFL, flags);
    struct timeval tmo = {ID_HTTP_TIMEOUT_MS / 1000, (ID_HTTP_TIMEOUT_MS % 1000) * 1000};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tmo, sizeof(tmo));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tmo, sizeof(tmo));
#endif
    return s;
}

static bool sendAll(idSocket s, const void *data, int len)
{
    const char *p = (const char *)data;
    while (len > 0)
    {
        int n = send(s, p, len, MSG_NOSIGNAL);
        if (n <= 0)
            return false;
        p += n;
        len -= n;
    }
    return true;
}

// The HTTP status (-1: no answer); the body in out (*outLen bytes, at most outMax)
static int httpRequest(const char *method, const char *path, const uint8_t *body, int bodyLen, uint8_t *out, int outMax,
                       int *outLen)
{
    if (outLen)
        *outLen = 0;
    idSocket s = httpConnect();
    if (s == ID_BAD_SOCKET)
        return -1;

    char head[512];
    int headLen = snprintf(head, sizeof(head),
                           "%s %s HTTP/1.1\r\nHost: %s:%d\r\nUser-Agent: linuxloader\r\nConnection: close\r\n"
                           "Content-Type: application/octet-stream\r\nContent-Length: %d\r\n\r\n",
                           method, path, host, port, bodyLen);
    if (!sendAll(s, head, headLen) || (bodyLen > 0 && !sendAll(s, body, bodyLen)))
    {
        idCloseSocket(s);
        return -1;
    }

    int cap = 4096 + (outMax > 0 ? outMax : 0), got = 0;
    char *resp = (char *)malloc(cap + 1);
    for (;;)
    {
        if (got == cap)
            break;
        int n = recv(s, resp + got, cap - got, 0);
        if (n <= 0)
            break;
        got += n;
    }
    idCloseSocket(s);
    resp[got] = '\0';

    int status = -1;
    if (got > 12 && strncmp(resp, "HTTP/1.", 7) == 0)
        status = atoi(resp + 9);
    char *bodyStart = strstr(resp, "\r\n\r\n");
    if (status > 0 && bodyStart && out && outLen)
    {
        bodyStart += 4;
        int n = got - (int)(bodyStart - resp);
        if (n > outMax)
            n = outMax;
        memcpy(out, bodyStart, n);
        *outLen = n;
    }
    free(resp);
    return status;
}

// ---------------------------------------------------------------------------------------------------------------------

static long fileSize(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 ? (long)st.st_size : -1;
}

static int readCard(uint8_t *buf, int max)
{
    FILE *f = fopen(cardPath, "rb");
    if (!f)
        return -1;
    int n = (int)fread(buf, 1, max, f);
    fclose(f);
    return n;
}

static void setPending(bool pending)
{
    if (pending)
    {
        FILE *f = fopen(pendingPath, "wb");
        if (f)
            fclose(f);
    }
    else
        remove(pendingPath);
}

static bool upload(void)
{
    uint8_t buf[4096];
    int n = readCard(buf, sizeof(buf));
    if (n != idCardSize)
    {
        log_warn("ID card server: card file has %d bytes (a card is %d), not sent", n, idCardSize);
        return false;
    }
    char path[128];
    snprintf(path, sizeof(path), "/id45/card/%s/%s", family, code);
    int status = httpRequest("PUT", path, buf, n, NULL, 0, NULL);
    if (status != 200)
    {
        log_warn("ID card server: sending the card to %s:%d failed (%d), kept here and sent next time", host, port,
                 status);
        return false;
    }
    setPending(false);
    log_warn("ID card server: card %s saved on %s:%d", code, host, port);
    return true;
}

static int uploadThread(void *unused)
{
    (void)unused;
    for (;;)
    {
        SDL_WaitSemaphore(uploadWanted);
        // The game writes the card in a few closes: send it once they are done
        SDL_Delay(300);
        while (SDL_TryWaitSemaphore(uploadWanted))
            ;
        SDL_LockMutex(selectLock);
        if (code[0])
            upload();
        SDL_UnlockMutex(selectLock);
    }
    return 0;
}

static const char *cardFamily(void)
{
    switch (gGrp)
    {
        case GROUP_ID4_EXP:
            return "id4exp";
        case GROUP_ID4_JAP:
            return "id4jp";
        case GROUP_ID5:
            switch (gId)
            {
                case INITIALD_5_JAP_SBQZ_REVA:
                case INITIALD_5_JAP_SBQZ_REVC:
                case INITIALD_5_JAP_SBQZ_REVF:
                    return "id5jp";
                default:
                    return "id5exp";
            }
        default:
            return NULL;
    }
}

static void makeDir(const char *path)
{
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

bool idCardServerActive(void)
{
    return active;
}

static void currentDir(char *out, size_t size)
{
#ifdef _WIN32
    if (!_getcwd(out, (int)size))
#else
    if (!getcwd(out, size))
#endif
        snprintf(out, size, ".");
}

// The server's host and port, its upload thread; no card loaded yet
static void serverStart(void)
{
    EmulatorConfig *config = getConfig();
    strncpy(host, config->arcServer, sizeof(host) - 1);
    char *colon = strrchr(host, ':');
    if (colon)
    {
        *colon = '\0';
        port = atoi(colon + 1);
    }
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    active = true;
    openLock = SDL_CreateMutex();
    uploadWanted = SDL_CreateSemaphore(0);
    SDL_DetachThread(SDL_CreateThread(uploadThread, "idCardServer", NULL));
}

static void serverUseCode(const char *newCode);

void idCardServerInit(void)
{
    EmulatorConfig *config = getConfig();
    const char *fam = cardFamily();
    if (!fam || !config->emulateIDCardReader)
        return;

    selectLock = SDL_CreateMutex();
    if (nfcReaderMode() != NFC_READER_EMULATED)
    {
        // The card held to the reader picks the player: no card loaded by itself, none until then
        realReader = true;
        strcpy(family, fam);
        config->idCardFileAutoload = 0;
        if (config->idCardFolder[0])
            snprintf(baseFolder, sizeof(baseFolder), "%s", config->idCardFolder);
        else
            currentDir(baseFolder, sizeof(baseFolder));
        if (config->arcServer[0] != '\0')
        {
            serverStart();
            log_warn("ID card server: %s cards on %s:%d, the player's picked by the card held to the reader", family,
                     host, port);
        }
        else
            log_warn("ID cards: the player's picked by the card held to the reader, kept in %s%cnfc-cards", baseFolder,
                     ID_SEP);
        return;
    }
    if (config->arcServer[0] == '\0')
        return;

    char wanted[32] = "";
    strncpy(wanted, config->aimeAccessCode, sizeof(wanted) - 1);
    if (strlen(wanted) != 20 || strspn(wanted, "0123456789") != 20)
    {
        log_error("ID card server: AIME_ACCESS_CODE must be the card's 20 digits (\"%s\"), cards stay in files", wanted);
        return;
    }
    strcpy(family, fam);
    serverStart();
    serverUseCode(wanted);
}

// The server's card of one access code into its own folder (the game's card folder from now on): the card written
// while the server could not be reached sent first, else the server's read
static void serverUseCode(const char *newCode)
{
    EmulatorConfig *config = getConfig();
    snprintf(code, sizeof(code), "%s", newCode);

    // The card's own folder, in the game's write folder: arcserver-cards/<family>-<access code>
    char cwd[MAX_PATH_LENGTH], folder[MAX_PATH_LENGTH];
    currentDir(cwd, sizeof(cwd));
    snprintf(folder, sizeof(folder), "%s%carcserver-cards", cwd, ID_SEP);
    makeDir(folder);
    snprintf(folder, sizeof(folder), "%s%carcserver-cards%c%s-%s", cwd, ID_SEP, ID_SEP, family, code);
    makeDir(folder);
    snprintf(cardPath, sizeof(cardPath), "%s%c%s", folder, ID_SEP, idTwoDigitsCardCount ? "InidCard00.crd" : "InidCrd000.crd");
    snprintf(pendingPath, sizeof(pendingPath), "%s%cnot-sent", folder, ID_SEP);
    strncpy(config->idCardFolder, folder, MAX_PATH_LENGTH - 1);

    log_warn("ID card server: %s card of %s on %s:%d, kept in %s", family, code, host, port, folder);

    // A card written while the server could not be reached is sent first: it is newer than the server's
    if (fileSize(pendingPath) >= 0 && fileSize(cardPath) == idCardSize)
    {
        log_warn("ID card server: the last card was not sent, sending it");
        upload();
        return;
    }

    static uint8_t buf[4096];
    int n = 0;
    char path[128];
    snprintf(path, sizeof(path), "/id45/card/%s/%s", family, code);
    int status = httpRequest("GET", path, NULL, 0, buf, sizeof(buf), &n);
    if (status == 200 && n == idCardSize)
    {
        FILE *f = fopen(cardPath, "wb");
        if (f)
        {
            fwrite(buf, 1, n, f);
            fclose(f);
        }
        log_warn("ID card server: card read (%d bytes)", n);
    }
    else if (status == 200)
        log_error("ID card server: the server's card has %d bytes, this game's cards have %d; local copy kept", n,
                  idCardSize);
    else if (status == 404)
    {
        if (fileSize(cardPath) == idCardSize)
        {
            log_warn("ID card server: the server has no card for %s, sending the copy kept here", code);
            setPending(true);
            upload();
        }
        else
            log_warn("ID card server: no card yet for %s, the game will hand out a new one", code);
    }
    else
        log_warn("ID card server: %s:%d did not answer (%d), playing with the copy kept here", host, port, status);
}

int arcServerRequest(const char *method, const char *path, const uint8_t *body, int bodyLen, uint8_t *out,
                     int outMax, int *outLen)
{
    if (outLen)
        *outLen = 0;
    if (!host[0])
    {
        // Not an Initial D card: the server taken from the settings here
        EmulatorConfig *config = getConfig();
        if (config->arcServer[0] == '\0')
            return -1;
        strncpy(host, config->arcServer, sizeof(host) - 1);
        char *colon = strrchr(host, ':');
        if (colon)
        {
            *colon = '\0';
            port = atoi(colon + 1);
        }
#ifdef _WIN32
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    }
    return httpRequest(method, path, body, bodyLen, out, outMax, outLen);
}

void idCardServerOpened(FILE *file, const char *path, const char *mode)
{
    (void)path;
    if (!active || !file || !mode || !(strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+')))
        return;
    SDL_LockMutex(openLock);
    for (int i = 0; i < ID_MAX_OPEN; i++)
    {
        if (!openForWrite[i])
        {
            openForWrite[i] = file;
            break;
        }
    }
    SDL_UnlockMutex(openLock);
}

void idCardServerClosed(FILE *file)
{
    if (!active || !file)
        return;
    bool written = false;
    SDL_LockMutex(openLock);
    for (int i = 0; i < ID_MAX_OPEN; i++)
    {
        if (openForWrite[i] == file)
        {
            openForWrite[i] = NULL;
            written = true;
        }
    }
    SDL_UnlockMutex(openLock);
    if (written)
    {
        setPending(true);
        SDL_SignalSemaphore(uploadWanted);
    }
}

static SDL_AtomicInt cardInside; // in the game's file card reader (cFileCardIF), as the game last asked

void idCardAsked(bool inside)
{
    SDL_SetAtomicInt(&cardInside, inside);
}

bool idCardInGame(void)
{
    return SDL_GetAtomicInt(&cardInside) != 0;
}

// A real card held to the reader (realCard.c, on a thread of its own: the server may take seconds): that access code's
// card becomes the game's. With ArcServer, the last player's card not sent yet goes first, then the new player's is
// read from the server; without, each player has a folder of their own, <ID_CARDFOLDER>/nfc-cards/<family>-<code>
bool idCardSelectPlayer(const char *newCode)
{
    if (!realReader)
        return false;
    EmulatorConfig *config = getConfig();
    if (active)
    {
        SDL_LockMutex(selectLock);
        if (code[0] && strcmp(code, newCode) != 0 && fileSize(pendingPath) >= 0 && fileSize(cardPath) == idCardSize)
        {
            log_warn("ID card server: the last player's card (%s) not sent yet: sent before the next one", code);
            upload();
        }
        serverUseCode(newCode);
        SDL_UnlockMutex(selectLock);
        return true;
    }
    char folder[MAX_PATH_LENGTH];
    snprintf(folder, sizeof(folder), "%s%cnfc-cards", baseFolder, ID_SEP);
    makeDir(folder);
    snprintf(folder, sizeof(folder), "%s%cnfc-cards%c%s-%s", baseFolder, ID_SEP, ID_SEP, family, newCode);
    makeDir(folder);
    strncpy(config->idCardFolder, folder, MAX_PATH_LENGTH - 1);
    log_warn("ID cards: the card of %s, kept in %s", newCode, folder);
    return true;
}
