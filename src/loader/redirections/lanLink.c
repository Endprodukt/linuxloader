// The cabinets of a link found on the network (lanLink.h), as windowsloader's LINK = AUTO: "LLLINK1 <game> <tag>
// <number> <chosen> <age>" broadcast on UDP 50766 to the PC's network (sharedLanAddress), a random tag telling the
// copies apart, the age in ms since the cabinet started. Choosing: heard until LINK_WAIT ms after the first of them
// started (windowEnd), then the smallest free number (taken: the numbers the others chose; the cabinets choosing at the
// same time take the free ones in the order they started, then of their address and tag), kept when no cabinet before
// it in that order says the same in the next 600 ms. Then said every 500 ms while the game runs, and the others' heard
// (lanLinkCount)

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "lanLink.h"
#include "filesystemShared.h"
#include "../config/config.h"
#include "../log/log.h"

#define LAN_LINK_PORT 50766
#define LAN_LINK_PEERS 32
#define LAN_LINK_ALIVE_MS 5000

typedef struct
{
    uint32_t ip; // network order
    unsigned tag;
    int number, chosen;
    DWORD heard, started; // started: when it began, by this PC's clock (its age heard)
} LanPeer;

static SOCKET linkSocket = INVALID_SOCKET;
static uint32_t linkMine, linkBroadcast;
static unsigned linkTag;
static DWORD linkStarted;
static char linkGame[64];
static int linkNumber, linkMaximum, linkStartCount;
static LanPeer peers[LAN_LINK_PEERS];
static int peerCount;
static SRWLOCK peerLock = SRWLOCK_INIT;

static void say(int number, int chosen)
{
    char text[128];
    int n = snprintf(text, sizeof(text), "LLLINK1 %s %08x %d %d %lu", linkGame, linkTag, number, chosen,
                     (unsigned long)(GetTickCount() - linkStarted));
    struct sockaddr_in to = {0};
    to.sin_family = AF_INET;
    to.sin_port = htons(LAN_LINK_PORT);
    to.sin_addr.s_addr = linkBroadcast;
    sendto(linkSocket, text, n, 0, (const struct sockaddr *)&to, sizeof(to));
}

// One message heard within ms: the peer's index, -1 for none (or one of this copy's, or another game's)
static int hear(int ms)
{
    fd_set set;
    FD_ZERO(&set);
    FD_SET(linkSocket, &set);
    struct timeval wait = {ms / 1000, (ms % 1000) * 1000};
    if (select(0, &set, NULL, NULL, &wait) <= 0)
        return -1;
    char text[160];
    struct sockaddr_in from;
    int length = sizeof(from);
    int n = recvfrom(linkSocket, text, sizeof(text) - 1, 0, (struct sockaddr *)&from, &length);
    if (n <= 0)
        return -1;
    text[n] = 0;
    char game[64];
    unsigned tag;
    int number, chosen;
    unsigned long age = 0;
    if (sscanf(text, "LLLINK1 %63s %x %d %d %lu", game, &tag, &number, &chosen, &age) < 4 || strcmp(game, linkGame) || tag == linkTag)
        return -1;
    AcquireSRWLockExclusive(&peerLock);
    int i = 0;
    while (i < peerCount && !(peers[i].ip == from.sin_addr.s_addr && peers[i].tag == tag))
        i++;
    if (i == peerCount)
    {
        if (peerCount == LAN_LINK_PEERS)
        {
            ReleaseSRWLockExclusive(&peerLock);
            return -1;
        }
        peerCount++;
        peers[i].ip = from.sin_addr.s_addr;
        peers[i].tag = tag;
        peers[i].number = 0;
        peers[i].chosen = 0;
    }
    int was = peers[i].chosen ? peers[i].number : 0;
    peers[i].number = number;
    peers[i].chosen = chosen;
    peers[i].heard = GetTickCount();
    peers[i].started = peers[i].heard - (DWORD)age;
    ReleaseSRWLockExclusive(&peerLock);
    if (chosen && number != was && linkNumber)
        log_warn("Link: cabinet %d is %s", number, inet_ntoa(from.sin_addr));
    return i;
}

static int alive(int i)
{
    return GetTickCount() - peers[i].heard < LAN_LINK_ALIVE_MS;
}

// Peer i before this cabinet in the order of choosing: started before it (by more than 300 ms), else the address,
// then the tag
static int before(int i)
{
    int gap = (int)(peers[i].started - linkStarted);
    if (gap < -300 || gap > 300)
        return gap < 0;
    uint32_t a = ntohl(peers[i].ip), b = ntohl(linkMine);
    return a != b ? a < b : peers[i].tag < linkTag;
}

// The end of the listening at the start: LINK_WAIT after the first cabinet started of those still choosing, so that
// all the cabinets started within it choose at the same time, each one knowing them all (the games that read the
// number of cabinets once). A cabinet started when the others have chosen (a link already playing): 1.5 s
static DWORD windowEnd(DWORD wait)
{
    DWORD first = linkStarted;
    int playing = 0;
    for (int i = 0; i < peerCount; i++)
    {
        if (!alive(i))
            continue;
        if (peers[i].chosen)
            playing = 1;
        else if ((int)(peers[i].started - first) < 0)
            first = peers[i].started;
    }
    DWORD end = playing ? linkStarted + 1500 : first + wait;
    return (int)(end - (linkStarted + 1000)) < 0 ? linkStarted + 1000 : end;
}

static int choose(void)
{
    int taken[LAN_LINK_PEERS + 2] = {0}, rank = 0;
    for (int i = 0; i < peerCount; i++)
    {
        if (!alive(i))
            continue;
        if (peers[i].chosen && peers[i].number >= 1 && peers[i].number <= linkMaximum)
            taken[peers[i].number] = 1;
        else if (!peers[i].chosen && before(i))
            rank++;
    }
    for (int number = 1; number <= linkMaximum; number++)
        if (!taken[number] && rank-- == 0)
            return number;
    return 0;
}

static DWORD WINAPI linkThread(void *unused)
{
    (void)unused;
    DWORD said = 0;
    for (;;)
    {
        if (GetTickCount() - said >= 500)
        {
            say(linkNumber, 1);
            said = GetTickCount();
        }
        hear(100);
    }
    return 0;
}

int lanLinkStart(int maximum)
{
    uint32_t mask;
    linkMaximum = maximum;
    snprintf(linkGame, sizeof(linkGame), "%s", getConfig()->gameShortTitle && getConfig()->gameShortTitle[0] ?getConfig()->gameShortTitle : "game");
    if (!sharedLanAddress(&linkMine, &mask))
    {
        log_warn("Link: LINK = AUTO but no network card for it: the cabinet stays alone");
        return 0;
    }
    linkBroadcast = linkMine | ~mask;
    WSADATA data;
    WSAStartup(MAKEWORD(2, 2), &data);
    linkSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    BOOL on = TRUE;
    setsockopt(linkSocket, SOL_SOCKET, SO_BROADCAST, (const char *)&on, sizeof(on));
    setsockopt(linkSocket, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on)); // two copies on one PC (a test)
    struct sockaddr_in local = {0};
    local.sin_family = AF_INET;
    local.sin_port = htons(LAN_LINK_PORT);
    if (linkSocket == INVALID_SOCKET || bind(linkSocket, (const struct sockaddr *)&local, sizeof(local)))
    {
        log_warn("Link: LINK = AUTO: UDP port %d not opened (%d): the cabinet stays alone", LAN_LINK_PORT, WSAGetLastError());
        return 0;
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    linkStarted = GetTickCount();
    linkTag = (unsigned)(counter.LowPart ^ GetCurrentProcessId() << 16 ^ GetTickCount() * 2654435761u);
    int wait = getConfig()->lanLinkWait;
    if (wait < 500 || wait > 30000)
        wait = 10000;
    struct in_addr mine = {0};
    mine.s_addr = linkMine;
    log_warn("Link: LINK = AUTO on %s, UDP %d: the cabinets running %s started within %d ms of the first (up to %d)", inet_ntoa(mine),
             LAN_LINK_PORT, linkGame, wait, linkMaximum);

    DWORD said = 0, again = 0;
    int number = 0;
    for (int round = 0; round < 4; round++)
    {
        while (round ? GetTickCount() - again < 300 : (int)(GetTickCount() - windowEnd((DWORD)wait)) < 0)
        {
            if (GetTickCount() - said >= 250)
            {
                say(0, 0);
                said = GetTickCount();
            }
            hear(50);
        }
        number = choose();
        if (!number)
            break;
        int clash = 0;
        for (DWORD t = GetTickCount(); GetTickCount() - t < 600 && !clash;)
        {
            if (GetTickCount() - said >= 150)
            {
                say(number, 1);
                said = GetTickCount();
            }
            int i = hear(50);
            clash = i >= 0 && peers[i].chosen && peers[i].number == number && before(i);
        }
        if (!clash)
            break;
        log_warn("Link: cabinet %d taken at the same time by another, chosen again", number);
        number = 0;
        again = GetTickCount();
    }
    if (!number)
    {
        log_warn("Link: LINK = AUTO: no free number among 1..%d: the cabinet stays alone", linkMaximum);
        return 0;
    }
    linkNumber = number;
    linkStartCount = lanLinkCount();
    char line[300];
    int at = snprintf(line, sizeof(line), "Link: AUTO: this cabinet is %d (%s)", number, inet_ntoa(mine));
    int others = 0;
    for (int i = 0; i < peerCount; i++)
        if (alive(i) && peers[i].chosen && peers[i].number != number)
        {
            struct in_addr a = {0};
            a.s_addr = peers[i].ip;
            at += snprintf(line + at, sizeof(line) - at, ", cabinet %d %s", peers[i].number, inet_ntoa(a));
            others++;
        }
    log_warn("%s%s", line, others ? "" : ", alone for now (the others added when they start)");
    HANDLE thread = CreateThread(NULL, 0, linkThread, NULL, 0, NULL);
    if (thread)
        CloseHandle(thread);
    return number;
}

int lanLinkStartCount(void)
{
    return linkStartCount;
}

uint32_t lanLinkAddress(int number)
{
    if (number == linkNumber)
        return linkMine;
    uint32_t address = 0;
    AcquireSRWLockShared(&peerLock);
    for (int i = 0; i < peerCount; i++)
        if (alive(i) && peers[i].chosen && peers[i].number == number)
            address = peers[i].ip;
    ReleaseSRWLockShared(&peerLock);
    return address;
}

int lanLinkCabinet(void)
{
    return linkNumber;
}

int lanLinkCount(void)
{
    if (!linkNumber)
        return 0;
    int highest = linkNumber;
    AcquireSRWLockShared(&peerLock);
    for (int i = 0; i < peerCount; i++)
        if (alive(i) && peers[i].chosen && peers[i].number > highest && peers[i].number <= linkMaximum)
            highest = peers[i].number;
    ReleaseSRWLockShared(&peerLock);
    return highest;
}
