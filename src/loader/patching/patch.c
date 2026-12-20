#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifdef __linux__
#include <arpa/inet.h>
#else
#include <ws2tcpip.h>
#endif
#include <glad/gl.h>
#include <stdbool.h>
#include "../../minhook/include/MinHook.h"
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>

// #endif
#define GL_GLEXT_PROTOTYPES
#include <sys/stat.h>

#include "../mainShared.h"
#include "../hardware/lindbergh/cardReader.h"
#include "../hardware/lindbergh/idCardServer.h"
#include "../config/config.h"
#include "../hardware/lindbergh/securityBoard.h"
#include "../hardware/namco/deadHeatIo.h"
#include "../hardware/namco/namcoHasp.h"
#include "../hardware/namco/n2Sound.h"
#include "../hardware/namco/n2CardPrinter.h"
#include "../redirections/filesystemShared.h"
#include "../elfLoader/elfCall.h"
#include "../hardware/gaelco/gaelcoIo.h"
#include "../hardware/rawthrills/cruisnBlast.h"
#include "../hardware/lindbergh/forceFeedback.h"
#include "../hardware/lindbergh/netOutputs.h"
#include "../hardware/lindbergh/hummerFfb.h"
#include "../hardware/lindbergh/outrunFfb.h"
#include "../hardware/lindbergh/srtvFfb.h"
#include "../agent/agent.h"
#include "../log/log.h"
#include "../graphics/shaderCache.h"
#include "../graphics/shaderPatches.h"
#include "../graphics/customCursor.h"
#include "../graphics/phFboFeedback.h"
#include "../graphics/glutBridge.h"
#include "../graphics/admBridge.h"
#include "flowControl.h"
#include "patchNetwork.h"
#include "../redirections/lanLink.h"
#include "../redirections/writeDir.h"
#include "../log/log.h"
#include <time.h>

// House of the Dead 4 has the TSC frequency (2,992,610,000 Hz) hard-coded.
// On any other CPU the value is wrong and everything driven by
// FrameRateMgr - including the cutscene event scripts - runs fast or slow in proportion.
//
// The TSC's rate does not move with the boost clocks: measured once, against a monotonic clock, when CPU_FREQ_GHZ is
// 0.0; any other value of the ini is used instead.

#ifdef _MSC_VER
#include <intrin.h>
#endif

static inline uint64_t readTsc(void)
{
#ifdef _MSC_VER
    return __rdtsc();
#else
    uint32_t low, high;
    __asm__ __volatile__("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | low;
#endif
}

static double monotonicNow(void)
{
#if defined(_WIN32)
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return (double)counter.QuadPart / (double)frequency.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
#endif
}

static void sleepMilliseconds(int milliseconds)
{
#if defined(_WIN32)
    Sleep(milliseconds);
#else
    struct timespec ts = {milliseconds / 1000, (long)(milliseconds % 1000) * 1000000L};
    nanosleep(&ts, NULL);
#endif
}

static uint64_t detectTscFrequency(void)
{
    static uint64_t cached = 0;

    if (cached != 0)
        return cached;

    double start = monotonicNow();
    uint64_t startTicks = readTsc();

    sleepMilliseconds(50);

    uint64_t endTicks = readTsc();
    double elapsed = monotonicNow() - start;

    if (elapsed <= 0.0)
        return 0;

    cached = (uint64_t)((double)(endTicks - startTicks) / elapsed);
    return cached;
}

// Returns the value to patch into the game, or 0 to leave the stock constant alone.
static uint64_t getPatchCpuFrequency(void)
{
    float configured = getConfig()->cpuFreqGhz;

    if (configured != 0.0f)
    {
        uint64_t hz = (uint64_t)(configured * 998000000.0);
        printf("CPU frequency: using configured CPU_FREQ_GHZ = %.3f (%llu Hz)\n", configured, (unsigned long long)hz);
        fflush(stdout);
        return hz;
    }

    uint64_t detected = detectTscFrequency();

    if (detected == 0)
    {
        printf("CPU frequency: detection failed, leaving the game's stock 2.99261 GHz constant\n");
        fflush(stdout);
        return 0;
    }

    log_info("CPU frequency: detected TSC %llu Hz (%.4f GHz), game stock is 2992610000 Hz - patching\n",
             (unsigned long long)detected, detected / 1e9);
    fflush(stdout);

    return detected;
}

// IzTimerInitialize keeps the frequency as a 64-bit value, but only the low dword is an immediate (+0x2f), the high
// dword is stored from a zeroed ECX. TSCs above 4.295 GHz (e.g. Ryzen 9950X) need it set:
// "xor ecx,ecx; mov [start_lo],ecx" (+0x0f, 9 bytes) becomes "mov ecx,hi; nop x4". The start count stores of ECX are
// dead anyway, rdtsc's EAX/EDX overwrite them right after.
static void patchHod4CpuFrequency(uint32_t izTimerInitialize)
{
    uint64_t cpuFreq = getPatchCpuFrequency();
    if (cpuFreq == 0)
        return;

    patchMemoryFromString(izTimerInitialize + 0x0f, "b90000000090909090");
    setVariable(izTimerInitialize + 0x10, (uint32_t)(cpuFreq >> 32));
    setVariable(izTimerInitialize + 0x2f, (uint32_t)cpuFreq);
}

extern uint32_t gId;
char elfID[4];
void *amDipswContextAddr;

extern void (*CPlayer_MainOri)(int);

extern void (*vf5SetBroadcastAddrOri)(int, int, char *);
extern void *customCursor;
extern void *touchCursor;
extern void *blankCursor;

extern void (*idWriteFileHeader)(void *);

// Namco's Dead Heat (US DRIVE rev. 6273): its HASP dongle answered as Team HackItUp's dh_emu.c does (logged in, a
// serial in what is read or decrypted) and its link group fixed to 1. Its PCB ID is the test menu's: dh_emu.c's fixed
// one (1, where clNet counts from 0) makes a cabinet alone on its link see a duplicate since this PC answers for the
// game's own address (networkBridge.cpp)
static void dhSerial(unsigned char *buffer, int length)
{
    static const char serial[] = "HACKITUP";
    for (int i = 0; i < length; i++)
        buffer[i] = (unsigned char)rand();
    memcpy(buffer, serial, length < (int)sizeof(serial) ? (size_t)length : sizeof(serial));
}

static int dhHaspLogin(int feature, void *vendorCode, void *handle)
{
    (void)feature;
    (void)vendorCode;
    (void)handle;
    return 0; // HASP_STATUS_OK
}

static int dhHaspRead(int handle, int file, int offset, int length, unsigned char *buffer)
{
    (void)handle;
    (void)file;
    (void)offset;
    dhSerial(buffer, length);
    return 0;
}

static int dhHaspDecrypt(int handle, unsigned char *buffer, int length)
{
    (void)handle;
    dhSerial(buffer, length);
    return 0;
}

static int dhLinkGroupId(int object, int other)
{
    (void)object;
    (void)other;
    return 1;
}

// Nirin without its handlebar's calibration (save0/testmode/handle_setting.lua, which only its test menu writes):
// clHandleSetting::read leaves zeros, and the input device's limits come out empty (both ends steer left). The test
// menu's reset is done then, as on a new cabinet: clHandleSetting::clear copies the default file of data/save through
// the save system and reads it; clHandleSetting::init then hands the values to the input device
static void nirinHandleRead(void)
{
    static const uintptr_t handleRead = 0x08089A20, handleClear = 0x08089F20;
    volatile int32_t *leftMax = (volatile int32_t *)0x091266AC, *rightMax = (volatile int32_t *)0x091266A8;
#ifdef _MSC_VER
    elfCall0((const void *)handleRead);
    if (*leftMax == *rightMax)
        elfCall0((const void *)handleClear);
#else
    ((void (*)(void))handleRead)();
    if (*leftMax == *rightMax)
        ((void (*)(void))handleClear)();
#endif
    log_info("Nirin: handlebar calibration %d (left) to %d (right)", *leftMax, *rightMax);
}

// Nirin's battle (clBattle, at 0x091C64A0, made with -netuse): each frame clBattle::update reads what the other
// cabinets sent. Its own state word (+0x2C: the PCB index in bits 0-1, the entry in 2-4, a challenger's entry in 5,
// the scene in 6-10, the master in 12, accepting challengers in 13) goes to the others, whose words land at
// +0x56C + 0x10 * their index; the course of each (+0x550) comes from the master. The race's challenger counts the
// others accepting (clBattle::getBattlePlayer) for two seconds before it gives up (clSeqIncursionSelectThread::
// waitBattle). Each change of these, of the connections (clNetwork's slots) and of the work space's incursion flags is
// logged, to see where a battle stops
static void (*nirinBattleUpdateOriginal)(void *battle);

static void nirinBattleUpdate(void *battle)
{
    static char last[256];
    nirinBattleUpdateOriginal(battle);
    const uint8_t *b = battle;
    const uint8_t *network = *(const uint8_t *const *)0x0892571C;
    const uint8_t *link = network ? *(const uint8_t *const *)network : NULL;
    const uint8_t *work = *(const uint8_t *const *)0x089256D8;
    char state[256];
    int length = snprintf(state, sizeof(state), "me %d state %04x course %d %d %d %d member %d%d%d%d",
                          *(const int *)(b + 0x28D08), *(const uint16_t *)(b + 0x2C), (int8_t)b[0x550],
                          (int8_t)b[0x551], (int8_t)b[0x552], (int8_t)b[0x553], b[0x28CEC], b[0x28CED], b[0x28CEE],
                          b[0x28CEF]);
    for (int i = 0; i < 4 && length > 0 && length < (int)sizeof(state); i++)
    {
        const uint8_t *slot = link ? link + 0x20 + 12 * i : NULL;
        int connected = slot && link[0x0C] && slot[4] && !slot[5] && !slot[6] && !*(const int *)(link + 0x58);
        length += snprintf(state + length, sizeof(state) - length, ", %d:%s%04x", i, connected ? "" : "off ",
                           *(const uint16_t *)(b + 0x56C + 0x10 * i));
    }
    if (work && length > 0 && length < (int)sizeof(state))
        snprintf(state + length, sizeof(state) - length, ", incursion %d switch %d guest %d", work[0x141], work[0x58],
                 work[0x14D]);
    if (strcmp(state, last) != 0)
    {
        strcpy(last, state);
        log_info("Nirin: battle %s", state);
    }
}

// Initial D 4's feedback board (cFeedbackSCI): the Sega servo board's 4-byte frames (84 torque, 85 vibration, 86
// viscosity...), written to its serial port by _sSCI::send, which only that board uses. The port is never opened
// (its initPolling is skipped): the frames go to the loader's FFB model, the agent and the network outputs, as the
// emulated drive board's do
static int idFeedbackSend(void *sci, const unsigned char *buffer, unsigned int length)
{
    (void)sci;
    if (buffer && length == 4)
    {
        netOutputsServo(buffer);
        agentDriveboard(buffer, 4);
        sdlFfbDriveboard(buffer, 4);
    }
    return (int)length;
}

static void idFeedbackInstall(void)
{
    void *send = findStaticFnAddr("_ZN5_sSCI4sendEPvj");
    if (send)
        detourFunction((size_t)send, idFeedbackSend);
    else
        log_warn("Initial D: _sSCI::send not found, no force feedback");
}

// [Game.mt3] LINK = AUTO: clTestMode::getPcbId (0 for cabinet 1, the field the test menu sets) and
// clTestMode::getTotalMachine (the cabinets linked now) from the link found on the network (lanLink.c)
static int mt3LinkPcbId(void)
{
    return lanLinkCabinet() - 1;
}

static int mt3LinkTotalMachine(void)
{
    static int said;
    int total = lanLinkCount();
    if (total != said)
        log_warn("Link: AUTO: TOTAL MACHINE %d, this cabinet PCB ID %d", total, lanLinkCabinet() - 1);
    said = total;
    return total;
}

// Dead Heat's engine (Dead Heat, Maximum Heat 3D), [Game.<short name>] LINK = AUTO: clNet::setPcbId (0 for cabinet 1)
// and clNet::setTotalMachine given the link's (lanLink.c) whatever the test menu passes; getTotalMachine the
// cabinets linked now, a cabinet started later joining
static void (*namcoSetPcbIdOriginal)(void *net, int id);
static void (*namcoSetTotalMachineOriginal)(void *net, int total);

static void namcoLinkSetPcbId(void *net, int id)
{
    if (id != lanLinkCabinet() - 1)
        log_warn("Link: AUTO: PCB ID %d of the test menu made %d", id, lanLinkCabinet() - 1);
    namcoSetPcbIdOriginal(net, lanLinkCabinet() - 1);
}

static void namcoLinkSetTotalMachine(void *net, int total)
{
    (void)total;
    namcoSetTotalMachineOriginal(net, mt3LinkTotalMachine());
}

static void namcoLinkAuto(size_t setPcbId, size_t setTotalMachine, size_t getTotalMachine)
{
    if (getConfig()->lanLink != 1)
        return;
    if (!lanLinkStart(4))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the test menu decides");
        return;
    }
    namcoSetPcbIdOriginal = trampolineHook((void *)setPcbId, namcoLinkSetPcbId, 0);
    namcoSetTotalMachineOriginal = trampolineHook((void *)setTotalMachine, namcoLinkSetTotalMachine, 0);
    detourFunction(getTotalMachine, mt3LinkTotalMachine);
}

// Gaelco's link settings, [Game.<short name>] LINK = AUTO (redirections/lanLink.c): their switch.bin (both saves,
// save0 and save1), a 16-byte header (cd ab 34 12, 0, its save count, the sum of the data's signed bytes) then
// Switch::sw, whose 32-bit fields at the given offsets are set; the sum made again. The number of files changed
static int gaelcoSwitchSet(const char *const paths[2], const int offsets[], const uint32_t values[], int count)
{
    int changed = 0;
    for (int s = 0; s < 2; s++)
    {
        char path[MAX_PATH];
        ConvertPath(path, paths[s], sizeof(path));
        FILE *f = writeDirFopen(path, "r+b");
        if (!f)
            continue;
        static unsigned char data[4096];
        size_t length = fread(data, 1, sizeof(data), f);
        static const unsigned char magic[4] = {0xcd, 0xab, 0x34, 0x12};
        int ok = length >= 16 && memcmp(data, magic, 4) == 0;
        for (int i = 0; i < count && ok; i++)
            ok = 16 + offsets[i] + 4 <= (int)length;
        if (ok)
        {
            for (int i = 0; i < count; i++)
                memcpy(data + 16 + offsets[i], &values[i], 4);
            int32_t sum = 0;
            for (size_t i = 16; i < length; i++)
                sum += (signed char)data[i];
            memcpy(data + 12, &sum, 4);
            fseek(f, 0, SEEK_SET);
            fwrite(data, 1, length, f);
            changed++;
        }
        fclose(f);
    }
    return changed;
}

// Tokyo Cop: its mode (+0x28: 1 master, 2 slave) and the master's address (+0x34, as the game keeps it: 90.0.0.232 is
// 0x5a0000e8), its own at +0x2c; Championship Tuning Race: its link number (+0x5c, 1 to 4, 0 alone)
static void gaelcoLinkAuto(void)
{
    if (getConfig()->lanLink != 1 || (gId != TOKYO_COP && gId != GAELCO_TUNING_RACE))
        return;
    if (!lanLinkStart(gId == TOKYO_COP ? 2 : 4))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the test menu decides");
        return;
    }
    int k = lanLinkCabinet(), total = lanLinkStartCount(), changed;
    if (gId == TOKYO_COP)
    {
        static const char *const paths[2] = {"/home/save0/switch.bin", "/home/save1/switch.bin"};
        static const int offsets[3] = {0x28, 0x2c, 0x34};
        uint32_t values[3] = {total < 2 ? 0u : k == 1 ? 1u : 2u, ntohl(lanLinkAddress(k)), ntohl(lanLinkAddress(1))};
        changed = gaelcoSwitchSet(paths, offsets, values, 3);
        log_warn("Link: AUTO: Tokyo Cop %s (%d cabinet(s)), %d switch.bin set", total < 2 ? "alone" : k == 1 ? "master" : "slave", total,
                 changed);
    }
    else
    {
        static const char *const paths[2] = {"/home/save0/switch.bin", "/home/save1/switch.bin"};
        static const int offsets[1] = {0x5c};
        uint32_t values[1] = {total < 2 ? 0u : (uint32_t)k};
        changed = gaelcoSwitchSet(paths, offsets, values, 1);
        log_warn("Link: AUTO: Tuning Race link %u (%d cabinet(s)), %d switch.bin set", values[0], total, changed);
    }
    if (!changed)
        log_warn("Link: AUTO: no switch.bin found to set (the test menu makes it): the test menu decides");
}

// Hummer Extreme (DVP-0079), [Game.hummer-ext] LINK = AUTO (redirections/lanLink.c): InitCall1 copies its backup's
// LINK ID (clBackup +0x50, 0 for the first cabinet) to clSqAppConf +8, then calls clSqAppConf::setTotalMachine(this,
// its backup's TOTAL MACHINE, +0x54), which sets +0xc and the linked flag (+4, TOTAL above 1). Replaced: the link's
// number - 1 and the cabinets started within the launch window, in clSqAppConf and in the backup; its four
// addresses (IP_CAB1 to 4) the cabinets found
static void hummerLinkSetTotalMachine(uint8_t *conf, int total)
{
    (void)total;
    int id = lanLinkCabinet() - 1, count = lanLinkStartCount();
    *(int *)(conf + 8) = id;
    *(int *)(conf + 0xc) = count;
    conf[4] = count > 1;
    uint8_t *backup = *(uint8_t **)0x0a55dcd8;
    if (backup)
    {
        *(int *)(backup + 0x50) = id;
        *(int *)(backup + 0x54) = count;
    }
    log_warn("Link: AUTO: Hummer's LINK ID %d, TOTAL MACHINE %d", id + 1, count);
}

static void hummerLinkAuto(size_t addresses)
{
    static char text[4][16];
    if (getConfig()->lanLink != 1)
        return;
    if (!lanLinkStart(4))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the test menu decides");
        return;
    }
    for (int k = 1; k <= 4; k++)
    {
        struct in_addr a;
        a.s_addr = lanLinkAddress(k);
        if (!a.s_addr)
            continue;
        snprintf(text[k - 1], sizeof(text[k - 1]), "%s", inet_ntoa(a));
        setVariable(addresses + 4 * (k - 1), (size_t)(void *)text[k - 1]);
    }
    detourFunction(0x08159214, hummerLinkSetTotalMachine);
}

// SEGA Race TV, [Game.srtv] LINK = AUTO (redirections/lanLink.c): its connection scene takes its cabinet ID (0 the
// MAIN, 1 to 3 the SUBs, 4 Stand Alone) from CGameAssignSetting::GetCabinetID only, then sets its address to
// 192.168.49.<ID + 1> (inet_addr, patchNetwork.c, turns 192.168.49.k into cabinet k's). Replaced: the link's number
// - 1, Stand Alone when this cabinet started alone; the test menu's setting stays as saved
static int srtvLinkCabinetId(void)
{
    return lanLinkStartCount() > 1 ? lanLinkCabinet() - 1 : 4;
}

static void srtvLinkAuto(void)
{
    if (getConfig()->lanLink != 1)
        return;
    if (!lanLinkStart(4))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the test menu decides");
        return;
    }
    detourFunction(0x08178850, srtvLinkCabinetId);
    if (lanLinkStartCount() > 1)
        log_warn("Link: AUTO: Race TV's cabinet ID %d (%s)", lanLinkCabinet(), lanLinkCabinet() == 1 ? "MAIN" : "SUB");
    else
        log_warn("Link: AUTO: Race TV alone, Stand Alone");
}

// OutRun 2 SP SDX Rev A, [Game.or2sp] LINK = AUTO (redirections/lanLink.c): InitNetwork reads its LINK ID and TOTAL
// MACHINE from asgGetLinkId and asgGetTotalMachine (the test menu's GAME ASSIGNMENTS), replaced by the link's number
// and the cabinets started within the launch window (alone: 1, no link). nlCbPrepare takes this cabinet's address and
// netmask (the EEPROM's) for its broadcast, and makes the other cabinets' addresses from its own (address - LINK ID +
// n, 0x8670c70 and their text at 0x8670c80), which recvThread compares with each datagram's source: the address and
// netmask become this PC's, the table the cabinets found, whatever their addresses
static int (*or2NlCbPrepareOriginal)(uint8_t *stat);

static int or2LinkId(void)
{
    return lanLinkStartCount() > 1 ? lanLinkCabinet() : 1;
}

static int or2LinkTotalMachine(void)
{
    return lanLinkStartCount() > 1 ? lanLinkStartCount() : 1;
}

static int or2LinkPrepare(uint8_t *stat)
{
    uint32_t lan = lanLinkAddress(lanLinkCabinet()), mask = 0, unused;
    if (!sharedLanAddress(&unused, &mask))
        mask = htonl(0xffffff00);
    struct in_addr a;
    a.s_addr = lan;
    snprintf((char *)stat + 0x28, 16, "%s", inet_ntoa(a));
    a.s_addr = mask;
    snprintf((char *)stat + 0x38, 16, "%s", inet_ntoa(a));
    int ok = or2NlCbPrepareOriginal(stat);
    int total = *(int *)(stat + 4);
    for (int i = 0; ok && i < total && i < 4; i++)
    {
        a.s_addr = lanLinkAddress(i + 1);
        if (!a.s_addr)
            continue;
        ((uint32_t *)0x08670c70)[i] = a.s_addr;
        snprintf((char *)0x08670c80 + 16 * i, 16, "%s", inet_ntoa(a));
    }
    log_warn("Link: AUTO: OutRun 2's network, %s node %d of %d", ok ? "ready" : "refused", *(int *)(stat + 8) + 1, total);
    return ok;
}

static void or2LinkAuto(void)
{
    if (getConfig()->lanLink != 1)
        return;
    if (!lanLinkStart(4))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the test menu decides");
        return;
    }
    detourFunction(0x080598c2, or2LinkId);
    detourFunction(0x080598d6, or2LinkTotalMachine);
    or2NlCbPrepareOriginal = trampolineHook((void *)0x08107924, or2LinkPrepare, 0);
    log_warn("Link: AUTO: OutRun 2's LINK ID %d, TOTAL MACHINE %d", or2LinkId(), or2LinkTotalMachine());
}

// OutRun 2 SP SDX Rev A's mix, [Game.<short name>] SOUND_MUSIC, SOUND_EFFECTS, SOUND_VOICES, SOUND_CARS: each group's
// own volume, scaled where the game sets it, read at each call (the Tab window's change heard at once). The game mixes
// for its cabinet's two front speakers alone (the rear and centre sends stay at 0), the sound already stereo. Its
// levels: the music 0.9 (less on some stages), the cars 0.7 to 1.0 by kind, the effects and the voices 0.7 alike,
// in a table (0x081dfe80) that Sound_Init and Sound_Ctrl copy. The voices are told from the effects by their cue
// sheet: SoundPlay plays every effect and voice, a cue of one of the cue sheets LoadSoundPack loads (0x085a578c, by
// pack: 0 to 2 Pack0 to 2, 3 to 6 VOICE1, 3, 4, 5, 7 AUTH, 8 VOICENEW). CRI refuses a volume above 1 (the sound then
// keeps its last one), ADX clips it: each scaled level stops at 1.
#define OR2_SE_VOLUME 0x085a580c
#define OR2_CUE_SHEETS 0x085a578c

static float or2SoundLevel(float level, int percent)
{
    float scaled = level * (float)percent / 100.0f;
    return scaled < 0.0f ? 0.0f : scaled > 1.0f ? 1.0f : scaled;
}

static int (*or2AdxSetVolumeOriginal)(int stream, float volume, long time);
static float (*or2IcsVolumeOriginal)(long kind, long value);
static int (*or2PlayCueOriginal)(void *player, void *cueSheet, int cue);
static void (*or2CriSetVolume)(void *player, float volume);

__attribute__((force_align_arg_pointer)) static int or2AdxSetVolume(int stream, float volume, long time)
{
    return or2AdxSetVolumeOriginal(stream, or2SoundLevel(volume, getConfig()->or2SoundMusic), time);
}

__attribute__((force_align_arg_pointer)) static float or2IcsVolume(long kind, long value)
{
    return or2SoundLevel(or2IcsVolumeOriginal(kind, value), getConfig()->or2SoundCars);
}

__attribute__((force_align_arg_pointer)) static int or2PlayCue(void *player, void *cueSheet, int cue)
{
    void *const *sheets = (void *const *)OR2_CUE_SHEETS;
    bool voice = cueSheet && (cueSheet == sheets[3] || cueSheet == sheets[4] || cueSheet == sheets[5] ||
                              cueSheet == sheets[6] || cueSheet == sheets[8]);
    EmulatorConfig *config = getConfig();
    or2CriSetVolume(player, or2SoundLevel(*(float *)OR2_SE_VOLUME, voice ? config->or2SoundVoices : config->or2SoundEffects));
    if (cueSheet && cueSheet == sheets[1])
        outrunFfbSound(cue); // the menus' clicks: the physics force feedback's notches
    return or2PlayCueOriginal(player, cueSheet, cue);
}

static void or2SoundMixer(void)
{
    // adxSetVolume: push ebp; xor eax, eax; mov ebp, esp. GetSoftwareVolumeICS: push ebp; mov ebp, esp; sub esp, 4.
    // SoundPlay's call of criAuPly_PlayCue
    static const uint8_t adxStart[] = {0x55, 0x31, 0xc0, 0x89, 0xe5};
    static const uint8_t icsStart[] = {0x55, 0x89, 0xe5, 0x83, 0xec, 0x04};
    uint8_t *adx = (uint8_t *)0x080d6460, *ics = (uint8_t *)0x080da4c6, *call = (uint8_t *)0x080da8d6;
    if (memcmp(adx, adxStart, sizeof(adxStart)) != 0 || memcmp(ics, icsStart, sizeof(icsStart)) != 0 || call[0] != 0xe8 ||
        (uintptr_t)call + 5 + *(int32_t *)(call + 1) != 0x081857a4)
    {
        log_warn("OutRun 2: the sound's code not as expected, the mix (SOUND_...) not applied");
        return;
    }
    or2CriSetVolume = (void (*)(void *, float))0x08185c56;
    or2PlayCueOriginal = (int (*)(void *, void *, int))0x081857a4;
    replaceCallAtAddress((size_t)call, or2PlayCue);
    or2AdxSetVolumeOriginal = trampolineHook(adx, or2AdxSetVolume, sizeof(adxStart));
    or2IcsVolumeOriginal = trampolineHook(ics, or2IcsVolume, sizeof(icsStart));
}

// Maximum Tune 3 and 3DX+, story mode: the real-time movie before a race is a period without a race, whose rival has
// no character (NONE). CConfigLoader::GetStoryRivalFeature finds no "ECharacter_NONE" in
// data/carconfig/ytConfigStory.txt, reads on to its end and, when its "%d%d%d" sscanf of the start position fails,
// prints a message then stores three locals it never set anyway. On the cabinet the stack happens to hold harmless
// values there; here it holds the loader's leftovers (pointers read as floats): the rival starts at 1e12, the race
// thread loops on a NaN odometer (Maximum Tune 3, MSVC) or crashes in the movie (3DX+). Without the stores, a failed
// read keeps the zeros the function begins with.
static void mt3RivalFeatureFix(void)
{
    const uint8_t *function = findStaticFnAddr("_ZN2yt13CConfigLoader20GetStoryRivalFeatureEPKc10ECharacteri");
    if (!function)
    {
        log_warn("Maximum Tune: GetStoryRivalFeature not found, its start position read not patched");
        return;
    }
    // cmp eax, 3 ; je +0x0c (over the message) ; mov dword ptr [esp], message
    static const uint8_t pattern[] = {0x83, 0xF8, 0x03, 0x74, 0x0C, 0xC7, 0x04, 0x24};
    for (size_t i = 0; i < 2900; i++)
    {
        if (memcmp(function + i, pattern, sizeof(pattern)) != 0)
            continue;
        const uint8_t *je = function + i + 3;
        if (je[2 + 0x3D] != 0xE9) // the jump that follows the three stores
            break;
        patchMemoryFromString((size_t)je, "753d"); // jne over the stores when fewer than three numbers were read
        log_info("Maximum Tune: a rival without a character keeps a zero start position (GetStoryRivalFeature)");
        return;
    }
    log_warn("Maximum Tune: GetStoryRivalFeature's start position read not recognized, not patched");
}

// Maximum Tune 3 and 3DX+ write their traces ("[mseqEntry] ...", the link's join steps) to clMain's stream, whose
// clLogBuf::sync cuts them in lines and drops them in this build: they go to the log. libstdc++'s streambuf keeps the
// written text from pbase (+0x10) to pptr (+0x14); sync empties it and gives the stream its priority back (+0x24, 7)
static int mt3LogBufSync(char *buffer)
{
    char *begin = *(char **)(buffer + 0x10), *end = *(char **)(buffer + 0x14);
    while (begin && begin < end)
    {
        const char *newline = memchr(begin, '\n', (size_t)(end - begin));
        int length = (int)((newline ? newline : end) - begin);
        if (length > 0)
            log_info("Maximum Tune: %.*s", length, begin);
        begin += length + 1;
    }
    *(char **)(buffer + 0x14) = *(char **)(buffer + 0x10);
    *(int *)(buffer + 0x24) = 7;
    return 0;
}

// Their menus take a choice when the accelerator goes above 0.7 (clMenuInput::exec: the event at +0x14, 1 for the
// accelerator, 2 for the brake, as the pedals cross it; the pedals are clInputDevice +0x30 and +0x34). Each crossing
// of the pedals and each event is logged, to tell a press of the cabinet's from one the game sees on its own
static void (*mt3MenuInputExecOriginal)(void *input);
static void *(*mt3InputDeviceOf)(int player);

static void mt3MenuInputExec(void *input)
{
    static int gasAbove, brakeAbove;
    mt3MenuInputExecOriginal(input);
    const char *device = mt3InputDeviceOf ? mt3InputDeviceOf(0) : NULL;
    float gas = device ? *(const float *)(device + 0x30) : 0, brake = device ? *(const float *)(device + 0x34) : 0;
    if ((gas > 0.7f) != gasAbove || (brake > 0.7f) != brakeAbove)
    {
        gasAbove = gas > 0.7f;
        brakeAbove = brake > 0.7f;
        log_info("Maximum Tune: menu pedals, accelerator %.3f, brake %.3f", gas, brake);
    }
    int event = *(const int *)((const char *)input + 0x14);
    if (event == 1 || event == 2)
        log_info("Maximum Tune: menu input, %s", event == 1 ? "accelerator (decide)" : "brake (cancel)");
}

// Maximum Tune 3DX+'s "USB DONGLE ERROR" box (clCoinDispThread::run): its key classes' state (clHasp, clHasp2: a
// status, 0 when the last call went well, then the handle; clHasp's low battery after them), and in link the other
// cabinets' errors (clNet::setHaspError, sent with the link's packets). Logged as warnings, on change: the cabinets'
// launcher logs those only
static int (*mt3Hasp2BoolOriginal)(const void *hasp2);
static void (*mt3SetHaspErrorOriginal)(void *net, int error);
static void *(*mt3HaspOf)(void);

static int mt3Hasp2Bool(const void *hasp2)
{
    static char last[128];
    int valid = mt3Hasp2BoolOriginal(hasp2);
    const int *state2 = *(const int *const *)hasp2;
    const void *hasp = mt3HaspOf ? mt3HaspOf() : NULL;
    const int *state = hasp ? *(const int *const *)hasp : NULL;
    char text[128];
    snprintf(text, sizeof(text), "clHasp status %d handle %d battery %s, clHasp2 status %d handle %d",
             state ? state[0] : 0, state ? state[1] : 0, state && ((const uint8_t *)state)[8] ? "low" : "ok",
             state2[0], state2[1]);
    if (strcmp(text, last) != 0)
    {
        strcpy(last, text);
        log_warn("Maximum Tune: HASP %s", text);
    }
    return valid;
}

static void mt3SetHaspError(void *net, int error)
{
    static int last = -1;
    if ((error & 1) != last)
    {
        last = error & 1;
        log_warn("Maximum Tune: HASP error sent to the link: %s", last ? "yes" : "no");
    }
    mt3SetHaspErrorOriginal(net, error);
}

static void mt3HaspTraceInstall(void)
{
    void *hasp2Bool = findStaticFnAddr("_ZNK7clHasp2cvbEv");
    void *setHaspError = findStaticFnAddr("_ZN5clNet12setHaspErrorEb");
    mt3HaspOf = findStaticFnAddr("_ZN6clHasp11getInstanceEv");
    if (hasp2Bool && mt3HaspOf)
        mt3Hasp2BoolOriginal = trampolineHook(hasp2Bool, mt3Hasp2Bool, 0);
    if (setHaspError)
        mt3SetHaspErrorOriginal = trampolineHook(setHaspError, mt3SetHaspError, 0);
}

// Maximum Heat 3D drawn for its cabinet's stereoscopic monitor (data/csv/monitor_3d.csv USE_3D, TYPE LINE_BY_LINE:
// each eye on every other line), unreadable on an ordinary screen, and its test menu has no 2D setting. Unless
// [Game.maxheat3d] STEREO_3D, clMonitor3D::Use3D answers no: the game draws in 2D, as with USE_3D FALSE
static int maximumHeat3dUse3d(const void *monitor)
{
    (void)monitor;
    return 0;
}

static void maximumHeat3dFlat(void)
{
    void *use3d = findStaticFnAddr("_ZNK11clMonitor3D5Use3DEv");
    if (!use3d)
    {
        log_warn("Maximum Heat 3D: clMonitor3D::Use3D not found, its picture stays in 3D");
        return;
    }
    detourFunction((size_t)use3d, maximumHeat3dUse3d);
    log_info("Maximum Heat 3D: drawn in 2D ([Game.maxheat3d] STEREO_3D for the 3D monitor)");
}

static void mt3LogBufInstall(void)
{
    void *sync = findStaticFnAddr("_ZN8clLogBuf4syncEv");
    if (sync)
        detourFunction((size_t)sync, mt3LogBufSync);
    else
        log_warn("Maximum Tune: clLogBuf::sync not found, its traces not logged");
    void *exec = findStaticFnAddr("_ZN11clMenuInput4execEv");
    mt3InputDeviceOf = findStaticFnAddr("_ZN13clInputDevice11getInstanceEi");
    if (exec && mt3InputDeviceOf)
        mt3MenuInputExecOriginal = trampolineHook(exec, mt3MenuInputExec, 0);
}

int amDongleInit()
{
    return 0;
}

int amDongleIsAvailable()
{
    return 1;
}

int amDongleUpdate()
{
    return 0;
}

int amDongleUserInfoEx(int a, int b, char *_arcadeContext)
{
    switch (gId)
    {
        case RAMBO_SBQL:
            memcpy(_arcadeContext, "SBQL", 4);
            break;
        case HUMMER_EXTREME_SBST:
        case HUMMER_EXTREME_MDX_SBTL:
            memcpy(_arcadeContext, "SBST", 4);
            break;
        case GHOST_SQUAD_EVOLUTION_SBNJ:
            memcpy(_arcadeContext, getConfig()->gameID, 4);
            break;
        case INITIALD_4_SBML_REVA:
        case INITIALD_4_SBML_REVB:
        case INITIALD_4_SBML_REVC:
        case INITIALD_4_SBML_REVD:
        case INITIALD_4_SBML_REVG:
        case INITIALD_4_SBML_REVZ:
        case INITIALD_4_EXP_SBNK_REVB:
        case INITIALD_4_EXP_SBNK_REVC:
        case INITIALD_4_EXP_SBNK_REVD:
        case INITIALD_5_JAP_SBQZ_REVA:
        case INITIALD_5_JAP_SBQZ_REVC:
        case INITIALD_5_JAP_SBQZ_REVF:
        case INITIALD_5_EXP_SBRY:
        case INITIALD_5_EXP20_SBTS:
        case INITIALD_5_EXP20_SBTS_REVA:
            memcpy(_arcadeContext, elfID, 4);
            break;
        default:
            break;
    }
    return 0;
}

int amDipswInit()
{
    uint32_t *amLibContext = (uint32_t *)amDipswContextAddr;
    *amLibContext = 1;
    return 0;
}

int amDipswExit()
{
    return 0;
}

int amDipswSetLed()
{
    return 0;
}

int amDongleIsDevelop()
{
    return 1;
}

int amDongleDecryptEx()
{
    return 0;
}

int amDongleSetIv()
{
    return 0;
}

int amDipswGetData(uint8_t *dip)
{
    uint8_t result;
    uint32_t data;

    securityBoardIn(0x38, &data);

    result = 0x00;
    if ((~data & 0x10) != 0)
        result |= 0x01; // Dip 7
    if ((~data & 0x20) != 0)
        result |= 0x02; // Dip 8
    if ((~data & 0x40) != 0)
        result |= 0x04; // Dip 1
    if ((~data & 0x80) != 0)
        result |= 0x08; // Dip 2
    if ((~data & 0x100) != 0)
        result |= 0x10; // Rotation Dip 3
    if ((~data & 0x200) != 0)
        result |= 0x20; // Resolution Dip 4
    if ((~data & 0x400) != 0)
        result |= 0x40; // Resolution Dip 5
    if ((~data & 0x800) != 0)
        result |= 0x80; // Resolution Dip 6
    *dip = result;
    return 0;
}

void _putConsole(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    char output[1000];
    vsprintf(output, format, args);
    printf("%s", output);
    va_end(args);
    printf("\n");
}

void _putConsoleSeparate(char *separator, char *str)
{
    if (!str)
        return;

    while (*str)
    {
        if (*str != ' ')
            putchar(*str);
        else
            putchar('\n');
        str++;
    }
    putchar('\n');
}

// Original snprintf in Outrun crashes sometimes so I replaced it
int or2snprintf(char *s, size_t n, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    if (format == NULL)
        return 0;

    int ret = vsnprintf(s, n, format, args);
    va_end(args);

    return ret;
}

extern bool gTriggerInsertKey;
int idCardSize = 0;
bool idTwoDigitsCardCount = false;

// cFileCardIF::emulation asks each frame for the key that inserts a card (0x1000) while it has none, for another one
// (0x20000) from the insertion to the end of the ejection
bool checkTrgOn(int param_1, long param_2)
{
    if (param_2 == 0x1000 || param_2 == 0x20000)
        idCardAsked(param_2 == 0x20000);
    if (param_2 == 0x1000 && (gTriggerInsertKey || getConfig()->idCardFileAutoload))
    {
        if (idCardFileExists(getConfig()->idCardFolder, idCardSize, idTwoDigitsCardCount))
            return true;
        return false;
    }
    return false;
}

// Harley-Davidson - Steering/Throttle Swap
static int (*originalAmJvspAckAnalogInput)(void *a, void *b, uint32_t channel, void *d) = NULL;
static int harleyAnalogRemapHook(void *a, void *b, uint32_t channel, void *d)
{
    uint32_t remappedChannel = channel;

    switch (channel)
    {
        case 0:
            remappedChannel = 1;
            break; /* Gas  → read physical Steer */
        case 1:
            remappedChannel = 0;
            break; /* Steer→ read physical Gas   */
        case 3:
            remappedChannel = 2;
            break; /* Brake→ read physical Ch2   */
        default:
            break;
    }

    return originalAmJvspAckAnalogInput(a, b, remappedChannel, d);
}

// Rambo has no reload button: on the cabinet the gun reloads when aimed off-screen. Every reload
// check in the game calls GunMgr_GetReloadOn(), hence the true answer while Reload (BUTTON_2) is held.
static uint32_t ramboGunMgrAddr;
static int ramboGetReloadOn(unsigned char player)
{
    uint32_t gunMgr = *(uint32_t *)(uintptr_t)ramboGunMgrAddr;
    if (gunMgr == 0)
        return 0;

    // Each player has a 0x30 byte input struct starting at 0x34, the off-screen flag is at +0x0c
    if (*(int *)(uintptr_t)(gunMgr + 0x34 + player * 0x30 + 0x0c))
        return 1;

    return getSwitch(player + 1, BUTTON_2);
}

#ifdef _WIN32
uint32_t bridgeGettid(void)
{
    return _getpid();
}

int patchSO(uintptr_t base, const char *soPath)
{
    switch (gId)
    {
        case GHOST_SQUAD_EVOLUTION_SBNJ:
        {
            if (strstr(myBasename((char *)soPath), "snd_util.so"))
            {
                replaceCallAtAddress(base + 0x671F2, bridgeGettid);
                replaceCallAtAddress(base + 0x67255, bridgeGettid);
            }
        }
        break;
        default:
            break;
    }
    return 0;
}
#endif

// Initial D 5, a new card's home area (seqCreateCard::tickHomeAreaInfo): with the server box in use, the screen
// shows the home area at this+0x98, an index into the areas from region 0x2f (CHN) to 0x35 ("***", the export's
// default). The constructor sets it (ALL.Net region - 0x2f) only when ALL.Net is authorized at that moment, and
// checkAuthResponce leaves the region unset for country JPN: the index is then garbage and the game crashes
// reading the area's name right after the driver's name. An index out of 0..6 becomes 6, "***".
#define ID5_HOME_AREA_OFFSET 0x98
#define ID5_HOME_AREAS 7
static void (*id5TickHomeAreaInfoOri)(void *self) = NULL;

static void id5TickHomeAreaInfo(void *self)
{
    int32_t *area = (int32_t *)((uint8_t *)self + ID5_HOME_AREA_OFFSET);
    if (*area < 0 || *area >= ID5_HOME_AREAS)
    {
        log_warn("Initial D 5: home area %d out of range, \"***\" used", *area);
        *area = ID5_HOME_AREAS - 1;
    }
    id5TickHomeAreaInfoOri(self);
}

static void id5HomeAreaFix(void)
{
    uint8_t *fn = (uint8_t *)findStaticFnAddr("_ZN13seqCreateCard16tickHomeAreaInfoEv");
    if (!fn)
        return;
    // The read this hook guards: mov edx,[esi+0x98]; lea eax,[edx+edx]
    static const uint8_t read[] = {0x8b, 0x96, ID5_HOME_AREA_OFFSET, 0x00, 0x00, 0x00, 0x8d, 0x04, 0x12};
    for (int i = 0; i < 0x600; i++)
    {
        if (memcmp(fn + i, read, sizeof(read)) == 0)
        {
            if (MH_CreateHook(fn, (void *)id5TickHomeAreaInfo, (void **)&id5TickHomeAreaInfoOri) != MH_OK)
                log_warn("Initial D 5: home area hook failed");
            return;
        }
    }
    log_warn("Initial D 5: seqCreateCard::tickHomeAreaInfo not recognized, home area not guarded");
}

// Initial D 4 and 5: [Network] ID_SEAT, the cabinet's seat, in place of the one kept in its backup EEPROM (the test
// menu's SEAT NUMBER: byte 0x23, 0 alone, 1, 2; id4/id5::cBackup_eeprom::getSeatNumber, cdecl, this on the stack).
// Every reader of the seat (the network's addresses, the pairing, the test menu) asks that function
static int idSeatValue = -1;
static int idGetSeatNumber(void *eeprom)
{
    (void)eeprom;
    static int logged;
    if (!logged++)
        log_warn("Initial D: the game asked its seat: %d", idSeatValue);
    return idSeatValue;
}

// Initial D 4 Export Rev B to D and Initial D 5 Export 2.0, [Game.<short name>] LINK = AUTO (redirections/lanLink.c):
// two seats. The link's number is the seat (ID_SEAT 1 or 2), the two cabinets' addresses ID_IP_SEAT_1 and 2; a
// cabinet started alone plays alone (ID_SEAT S), whatever the test menu says
static void idLinkAuto(void)
{
    EmulatorConfig *config = getConfig();
    // The versions whose seats' addresses are patched below
    if (config->lanLink != 1 || (gId != INITIALD_4_EXP_SBNK_REVB && gId != INITIALD_4_EXP_SBNK_REVC &&
                                 gId != INITIALD_4_EXP_SBNK_REVD && gId != INITIALD_5_EXP20_SBTS && gId != INITIALD_5_EXP20_SBTS_REVA))
        return;
    if (!lanLinkStart(2))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the test menu decides");
        return;
    }
    if (lanLinkStartCount() > 1 && lanLinkAddress(1) && lanLinkAddress(2))
    {
        struct in_addr a;
        snprintf(config->idSeat, sizeof(config->idSeat), "%d", lanLinkCabinet());
        a.s_addr = lanLinkAddress(1);
        snprintf(config->idIpSeat1, sizeof(config->idIpSeat1), "%s", inet_ntoa(a));
        a.s_addr = lanLinkAddress(2);
        snprintf(config->idIpSeat2, sizeof(config->idIpSeat2), "%s", inet_ntoa(a));
        log_warn("Link: AUTO: Initial D's seat %d, seats at %s and %s", lanLinkCabinet(), config->idIpSeat1, config->idIpSeat2);
    }
    else
    {
        strcpy(config->idSeat, "S");
        log_warn("Link: AUTO: Initial D alone");
    }
}

static void idSeatOverride(void)
{
    const char *seat = getConfig()->idSeat;
    if (!seat[0])
        return;
    idSeatValue = seat[0] == '1' ? 1 : seat[0] == '2' ? 2 : 0;
    static const char *names[] = {"_ZN3id514cBackup_eeprom13getSeatNumberEv", "_ZN3id414cBackup_eeprom13getSeatNumberEv"};
    for (int i = 0; i < 2; i++)
    {
        void *fn = findStaticFnAddr(names[i]);
        if (!fn)
            continue;
        if (MH_CreateHook(fn, (void *)idGetSeatNumber, NULL) == MH_OK)
            log_warn("Initial D: seat %s (ID_SEAT), not the test menu's", idSeatValue == 1 ? "1" : idSeatValue == 2 ? "2" : "alone");
        else
            log_warn("Initial D: the seat's hook failed, the test menu's kept");
        return;
    }
    log_warn("Initial D: cBackup_eeprom::getSeatNumber not found, ID_SEAT ignored");
}

// Initial D 5 with the server box in use (isUseServerBox): seqInitNetwork::tickInitStoreNetwork waits up to 180 s
// (add eax,0x2bf20) for the shop's server box (cStoreMonitor), "Initializing IN-SHOP Network...", then goes on without
// it. There is no box here: 5 s, then ALL.Net (ArcServer) as before.
static void id5StoreNetworkWait(void)
{
    // The step's own function, and its copy inlined in seqInitNetwork::onTick (the one that runs)
    static const char *fns[] = {"_ZN14seqInitNetwork20tickInitStoreNetworkEv", "_ZN14seqInitNetwork6onTickEPv"};
    static const uint8_t wait[] = {0x05, 0x20, 0xbf, 0x02, 0x00};
    int patched = 0;
    for (int f = 0; f < 2; f++)
    {
        uint8_t *fn = (uint8_t *)findStaticFnAddr(fns[f]);
        for (int i = 0; fn && i < 0x600; i++)
        {
            if (memcmp(fn + i, wait, sizeof(wait)) == 0)
            {
                patchMemoryFromString((size_t)(fn + i + 1), "88130000"); // 5000 ms
                patched++;
            }
        }
    }
    if (patched == 0)
        log_warn("Initial D 5: tickInitStoreNetwork not recognized, the server box wait stays 180 s");
}

int initPatch()
{
    EmulatorConfig *config = getConfig();
    int GPUVendor = getConfig()->GPUVendor;

    if (config->gameGroup == GROUP_ID5)
    {
        id5HomeAreaFix();
        id5StoreNetworkWait();
    }
    idLinkAuto(); // [Game.<short name>] LINK = AUTO, before the seat and its addresses are read
    if (config->gameGroup == GROUP_ID5 || config->gameGroup == GROUP_ID4_EXP || config->gameGroup == GROUP_ID4_JAP)
        idSeatOverride();

    switch (gId)
    {
        case AFTER_BURNER_CLIMAX_SBLR: // DVP-0009
        {
            // Security
            detourFunction(0x081e2c78, amDongleInit);
            detourFunction(0x081e2fc6, amDongleIsAvailable);
            detourFunction(0x081e2ef2, amDongleUpdate);
            patchMemoryFromString(0x08064cfe, "9090909090"); // check_security_error  Call set_error
            patchMemoryFromString(0x08064d04, "00");
            // Fixes
            detourFunction(0x081e2bae, amDipswGetData);
            detourFunction(0x081e2c26, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ca0a8;
            detourFunction(0x081e2a9c, amDipswInit);
            detourFunction(0x081e2b38, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e1e4, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);
        }
        break;
        case AFTER_BURNER_CLIMAX_SBLR_REVA: // DVP-0009A
        {
            // Security
            detourFunction(0x081e33c0, amDongleInit);
            detourFunction(0x081e370e, amDongleIsAvailable);
            detourFunction(0x081e363a, amDongleUpdate);
            patchMemoryFromString(0x08064cf6, "9090909090");
            patchMemoryFromString(0x08064cfc, "00");
            // Fixes
            detourFunction(0x081e32f6, amDipswGetData);
            detourFunction(0x081e336e, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ca168;
            detourFunction(0x081e31e4, amDipswInit);
            detourFunction(0x081e3280, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e1e4, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);

            // Network
            // detourFunction(0x080fc892, abcSetNetworkInterface);
            // patchMemory(0x080fbbee, "9090");
            // patchMemory(0x080fbbf4, "9090");
        }
        break;
        case AFTER_BURNER_CLIMAX_SBLR_REVB: // DVP-0009B
        {
            // Security
            detourFunction(0x081e3424, amDongleInit);
            detourFunction(0x081e3772, amDongleIsAvailable);
            detourFunction(0x081e369e, amDongleUpdate);
            patchMemoryFromString(0x08064cfe, "9090909090");
            patchMemoryFromString(0x08064d04, "00");
            // Fixes
            detourFunction(0x081e335a, amDipswGetData);
            detourFunction(0x081e33d2, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ca168;
            detourFunction(0x081e3248, amDipswInit);
            detourFunction(0x081e32e4, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e1ec, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);

            // Network
            // detourFunction(0x080fc89a, abcSetNetworkInterface);

            //            detourFunction(0x08058486, _putConsole);

            // replaceCallAtAddress(0x080fd404, abcBind);
            // replaceCallAtAddress(0x080fd4bd, abcRecvFrom);
        }
        break;
        case AFTER_BURNER_CLIMAX_SDX_SBMN: // DVP-0018
        {
            // Security
            detourFunction(0x081e4980, amDongleInit);
            detourFunction(0x081e4cce, amDongleIsAvailable);
            detourFunction(0x081e4bfa, amDongleUpdate);
            detourFunction(0x08064d76, stubRetZero);
            // Fixes
            detourFunction(0x081e48b6, amDipswGetData);
            detourFunction(0x081e492e, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ccc28;
            detourFunction(0x081e47a4, amDipswInit);
            detourFunction(0x081e4840, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e244, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);
        }
        break;
        case AFTER_BURNER_CLIMAX_SDX_SBMN_REVA: // DVP-0018A
        {
            // Security
            detourFunction(0x081e4968, amDongleInit);
            detourFunction(0x081e4cb6, amDongleIsAvailable);
            detourFunction(0x081e4be2, amDongleUpdate);
            patchMemoryFromString(0x08064dc4, "9090909090");
            patchMemoryFromString(0x08064dca, "00");
            // Fixes
            detourFunction(0x081e489e, amDipswGetData);
            detourFunction(0x081e4916, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ccc28;
            detourFunction(0x081e478c, amDipswInit);
            detourFunction(0x081e4828, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e24c, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);
            // Network
            // detourFunction(0x080fcbca, abcSetNetworkInterface);
            // patchMemory(0x080fbbee, "9090");
            // patchMemory(0x080fbbf4, "9090");
        }
        break;
        case AFTER_BURNER_CLIMAX_SE_SBLR: // DVP-0031
        {
            // Security
            detourFunction(0x081e3470, amDongleInit);
            detourFunction(0x081e37be, amDongleIsAvailable);
            detourFunction(0x081e36ea, amDongleUpdate);
            patchMemoryFromString(0x08064cf6, "9090909090");
            patchMemoryFromString(0x08064cfc, "00");
            // Fixes
            detourFunction(0x081e33a6, amDipswGetData);
            detourFunction(0x081e341e, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ca168;
            detourFunction(0x081e3294, amDipswInit);
            detourFunction(0x081e3330, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e1e4, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);
        }
        break;
        case AFTER_BURNER_CLIMAX_SE_SBLR_REVA: // DVP-0031A
        {
            // Security
            detourFunction(0x081e3458, amDongleInit);
            detourFunction(0x081e37a6, amDongleIsAvailable);
            detourFunction(0x081e36d2, amDongleUpdate);
            patchMemoryFromString(0x08064cfe, "9090909090");
            patchMemoryFromString(0x08064d04, "00");
            // Fixes
            detourFunction(0x081e338e, amDipswGetData);
            detourFunction(0x081e3406, amDipswSetLed);

            amDipswContextAddr = (void *)0x0a0ca168;
            detourFunction(0x081e327c, amDipswInit);
            detourFunction(0x081e3318, amDipswExit);

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804e1ec, gl_ProgramStringARB);
            }
            // Disable Controllers
            detourFunction((size_t)findStaticFnAddr("_Z11init_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11ctrl_io_usbv"), stubReturn);
            detourFunction((size_t)findStaticFnAddr("_Z11dest_io_usbv"), stubReturn);
        }
        break;
        case GHOST_SQUAD_EVOLUTION_SBNJ:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x080984fe, _putConsole);
            }
            // Security
            detourFunction(0x08183046, amDongleInit);
            detourFunction(0x08181a91, amDongleIsAvailable);
            detourFunction(0x081824f5, amDongleUpdate);
            detourFunction(0x080e7ee8, stubRetOne); // stub check_dongle_validate
            patchMemoryFromString(0x080e7db2, "01");
            // Fixes
            amDipswContextAddr = (void *)0x0aeafc28; // Address of amDipswContext
            detourFunction(0x08181824, amDipswInit);
            detourFunction(0x081818a8, amDipswExit);
            detourFunction(0x0818191d, amDipswGetData);
            detourFunction(0x08181994, stubRetZero);
            patchMemoryFromString(0x080f37dd, "EB"); // patch to prevent memory assignment error
            // Stop the extra inputs by removing io_glut_init
            detourFunction(0x080e7f94, stubRetZero);

            cacheModedShaderFiles();
            if (GPUVendor != NVIDIA_GPU)
            {
                gsEvoElfShaderPatcher();
                detourFunction(0x0804c334, gl_ProgramStringARB);
            }

            if (config->gsevoCrosshairAlwaysOn)
            {
                // Built-in CrossHairs Always On
                detourFunction(0x080e4e3a, stubReturn);
                detourFunction(0x080e4e00, stubReturn);
            }
            else if (config->gsevoCrosshairAlwaysOff)
            {
                // Built-in CrossHairs Always Off
                detourFunction(0x080e4e18, stubRetZero);
            }
        }
        break;
        case HARLEY_DAVIDSON_SBRG:
        {
            // Security
            detourFunction(0x08395ede, amDongleInit);
            detourFunction(0x083949b6, amDongleIsDevelop);
            detourFunction(0x0818ba08, stubRetZero);
            detourFunction(0x0818b9ce, stubRetZero);

            // Fixes
            amDipswContextAddr = (void *)0x0abe35a8;
            detourFunction(0x0839472c, amDipswInit);
            detourFunction(0x083947b0, amDipswExit);
            detourFunction(0x08394825, amDipswGetData);
            detourFunction(0x08395da5, amDongleUserInfoEx);

            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheModedShaderFiles();
                cacheNnstdshader();
                patchMemoryFromString(0x082646b3, "01"); // Compile using CGC
                replaceCallAtAddress(0x082d48ac, compileWithCGC);
                replaceCallAtAddress(0x082d4b3b, compileWithCGC);
            }
            if (getConfig()->harleyAnalogRemap)
                originalAmJvspAckAnalogInput = trampolineHook((void *)0x08398737, harleyAnalogRemapHook, 6);
        }
        break;
        case HUMMER_SBQN: // DVP-0057
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x0a6eac0c, 2); // amBackupDebugLevel
                setVariable(0x0a6eac20, 2); // amCreditDebugLevel
                setVariable(0x0a6eae78, 2); // amDipswDebugLevel
                setVariable(0x0a6eae7c, 2); // amDongleDebugLevel
                setVariable(0x0a6eae80, 2); // amEepromDebugLevel
                setVariable(0x0a6eae84, 2); // amHwmonitorDebugLevel
                setVariable(0x0a6eae88, 2); // amJvsDebugLevel
                setVariable(0x0a6eae8c, 2); // amLibDebugLevel
                setVariable(0x0a6eae90, 2); // amMiscDebugLevel
                setVariable(0x0a6eae94, 2); // amOsinfoDebugLevel
                setVariable(0x0a6eae98, 2); // amSysDataDebugLevel
                setVariable(0x0a6eaea0, 2); // bcLibDebugLevel
            }

            // Security
            detourFunction(0x083dd7d2, amDongleInit);
            detourFunction(0x083dc21d, amDongleIsAvailable);
            detourFunction(0x083dcc81, amDongleUpdate);
            detourFunction(0x083dc23a, amDongleIsDevelop);
            detourFunction(0x083dd699, amDongleUserInfoEx);
            detourFunction(0x080f4ea8, stubRetMinusOne);   // checkError
            detourFunction(0x083dd186, amDongleDecryptEx); // Return 0
            detourFunction(0x083dc9b9, amDongleSetIv);     // Retrun 0

            // Security Board
            amDipswContextAddr = (void *)0x0a6f38e8;
            detourFunction(0x083dbfb0, amDipswInit);
            detourFunction(0x083dc034, amDipswExit);
            detourFunction(0x083dc0a9, amDipswGetData);
            detourFunction(0x083dc120, amDipswSetLed);

            // Networking
            detourFunction(0x083e3f79, stubRetZero); // amOsinfoModifyNetworkAdr
            detourFunction(0x083e460b, stubRetZero); // amOsinfoModifyNetworkProperty

            // While we can't get into the test menu, immidiately return from the
            // call to clSteerErrorDisp::run that complains about the calibration
            // values.
            patchMemoryFromString(0x082e99ec, "C3");
            // Fixes Black screen after finishing the race
            patchMemoryFromString(0x08078b84, "C3");

            detourFunction(0x082b650a, stubReturn); // adx_err_callback
            // detourFunction(0x082d2414, stubReturn); // clSerialLindbergh::send
            // detourFunction(0x082d252c, stubReturn); // clSerialLindbergh::receive

            // Shader patching
            cacheModedShaderFiles();
            detourFunction(0x0804f480, gl_XGetProcAddressARB);

            // Set IPs
            hummerSetIPs(0x09b30258);

            // Forces FFB command output
            if (getConfig()->emulateDriveboard)
                detourFunction(0x082cdd1a, stubRetZero);
        }
        break;
        case HUMMER_SBQN_REVB: // DVP-0057B
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x0a6e9fac, 2); // amBackupDebugLevel
                setVariable(0x0a6e9fc0, 2); // amCreditDebugLevel
                setVariable(0x0a6ea218, 2); // amDipswDebugLevel
                setVariable(0x0a6ea21c, 2); // amDongleDebugLevel
                setVariable(0x0a6ea220, 2); // amEepromDebugLevel
                setVariable(0x0a6ea224, 2); // amHwmonitorDebugLevel
                setVariable(0x0a6ea228, 2); // amJvsDebugLevel
                setVariable(0x0a6ea22c, 2); // amLibDebugLevel
                setVariable(0x0a6ea230, 2); // amMiscDebugLevel
                setVariable(0x0a6ea234, 2); // amOsinfoDebugLevel
                setVariable(0x0a6ea238, 2); // amSysDataDebugLevel
                setVariable(0x0a6ea240, 2); // bcLibDebugLevel
            }

            // Security
            detourFunction(0x083dcbf6, amDongleInit);
            detourFunction(0x083db641, amDongleIsAvailable);
            detourFunction(0x083dc0a5, amDongleUpdate);
            detourFunction(0x083db65e, amDongleIsDevelop);
            detourFunction(0x083dcabd, amDongleUserInfoEx);
            detourFunction(0x080f4e04, stubRetMinusOne);   // checkError
            detourFunction(0x083dc5aa, amDongleDecryptEx); // Return 0
            detourFunction(0x083dbddd, amDongleSetIv);     // Retrun 0

            // Security Board
            amDipswContextAddr = (void *)0x0a6f2c88;
            detourFunction(0x083db3d4, amDipswInit);
            detourFunction(0x083db458, amDipswExit);
            detourFunction(0x083db4cd, amDipswGetData);
            detourFunction(0x083db544, amDipswSetLed);

            // Networking
            detourFunction(0x083e339d, stubRetZero); // amOsinfoModifyNetworkAdr
            detourFunction(0x083e3a2f, stubRetZero); // amOsinfoModifyNetworkProperty

            // // While we can't get into the test menu, immidiately return from the
            // // call to clSteerErrorDisp::run that complains about the calibration
            // // values.
            patchMemoryFromString(0x082e8f48, "C3");
            // // Fixes Black screen after finishing the race
            patchMemoryFromString(0x08078b4c, "C3");

            detourFunction(0x082b5e4a, stubReturn); // adx_err_callback
            // detourFunction(0x082d199c, stubReturn); // clSerialLindbergh::send
            // detourFunction(0x082d1ab4, stubReturn); // clSerialLindbergh::receive

            // Shader patching
            cacheModedShaderFiles();
            detourFunction(0x0804f480, gl_XGetProcAddressARB);

            // Set IPs
            hummerSetIPs(0x09b2f638);

            // Forces FFB command output
            if (getConfig()->emulateDriveboard)
                detourFunction(0x082cd2a2, stubRetZero);
        }
        break;
        case HUMMER_EXTREME_SBST: // DVP-0079
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x0a79a834, 2); // amAdtecDebugLevel
                setVariable(0x0a79a838, 2); // amAtaDebugLevel
                setVariable(0x0a79a83c, 2); // amBackupDebugLevel
                setVariable(0x0a79a840, 2); // amCreditDebugLevel
                setVariable(0x0a79aa98, 2); // amDipswDebugLevel
                setVariable(0x0a79aa9c, 2); // amDongleDebugLevel
                setVariable(0x0a79aaa0, 2); // amEepromDebugLevel
                setVariable(0x0a79aaa4, 2); // amHwmonitorDebugLevel
                setVariable(0x0a79aaa8, 2); // amJvsDebugLevel
                setVariable(0x0a79aaac, 2); // amLibDebugLevel
                setVariable(0x0a79aab0, 2); // amMiscDebugLevel
                setVariable(0x0a79aab4, 2); // amOsinfoDebugLevel
                setVariable(0x0a79a830, 2); // amsLibDebugLevel
                setVariable(0x0a79aab8, 2); // amSysDataDebugLevel
                setVariable(0x0a79aac0, 2); // bcLibDebugLevel
            }

            // Security
            detourFunction(0x0831c0d1, amDongleInit);
            detourFunction(0x0831a95d, amDongleIsAvailable);
            detourFunction(0x0831b47e, amDongleUpdate);
            detourFunction(0x0831a97a, amDongleIsDevelop);
            detourFunction(0x0831bf97, amDongleUserInfoEx);
            detourFunction(0x0831668c, stubRetZero);       // amsInit
            detourFunction(0x08170654, stubRetMinusOne);   // checkError
            detourFunction(0x0831b982, amDongleDecryptEx); // Return 0
            detourFunction(0x0831b08b, amDongleSetIv);     // Retrun 0
            patchMemoryFromString(0x082b4d51, "00");
            patchMemoryFromString(0x082b5163, "00");
            patchMemoryFromString(0x082b5306, "00");
            patchMemoryFromString(0x082b570f, "00");
            patchMemoryFromString(0x082b57c8, "909090909090");

            // Security Board
            amDipswContextAddr = (void *)0x0a7aefe8;
            detourFunction(0x0831a6f0, amDipswInit);
            detourFunction(0x0831a774, amDipswExit);
            detourFunction(0x0831a7e9, amDipswGetData);
            detourFunction(0x0831a85f, amDipswSetLed);

            // Networking
            detourFunction(0x08323886, stubRetZero); // amOsinfoModifyNetworkAdr
            detourFunction(0x0832386b, stubRetZero); // amOsinfoModifyNetworkProperty

            // While we can't get into the test menu, immidiately return from the
            // call to clSteerErrorDisp::run that complains about the calibration
            // values.
            patchMemoryFromString(0x080e8b40, "C3");
            // Fixes Black screen after finishing the race
            patchMemoryFromString(0x0811d0c0, "C3");

            // Shader patching
            cacheModedShaderFiles();
            detourFunction(0x0807a9dc, gl_XGetProcAddressARB);

            // Set IPs
            hummerSetIPs(0x09c2fe90);
            hummerLinkAuto(0x09c2fe90); // [Game.hummer-ext] LINK = AUTO
            hummerFfbInstall();         // the car and the menus read for FFB_PHYSICS

            // Forces FFB command output
            if (getConfig()->emulateDriveboard)
                detourFunction(0x080cffb4, stubRetZero);

#ifdef _WIN32
            // INT 80
            replaceCallAtAddress(0x083757b6, bridgeGettid);
            replaceCallAtAddress(0x08375819, bridgeGettid);
#endif
        }
        break;
        case HUMMER_EXTREME_MDX_SBTL: // DVP-0083
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x0a7ae7b4, 2); // amAdtecDebugLevel
                setVariable(0x0a7ae7b8, 2); // amAtaDebugLevel
                setVariable(0x0a7ae7bc, 2); // amBackupDebugLevel
                setVariable(0x0a7ae7c0, 2); // amCreditDebugLevel
                setVariable(0x0a7aea18, 2); // amDipswDebugLevel
                setVariable(0x0a7aea1c, 2); // amDongleDebugLevel
                setVariable(0x0a7aea20, 2); // amEepromDebugLevel
                setVariable(0x0a7aea24, 2); // amHwmonitorDebugLevel
                setVariable(0x0a7aea28, 2); // amJvsDebugLevel
                setVariable(0x0a7aea2c, 2); // amLibDebugLevel
                setVariable(0x0a7aea30, 2); // amMiscDebugLevel
                setVariable(0x0a7aea34, 2); // amOsinfoDebugLevel
                setVariable(0x0a7ae7b0, 2); // amsLibDebugLevel
                setVariable(0x0a7aea38, 2); // amSysDataDebugLevel
                setVariable(0x0a7aea40, 2); // bcLibDebugLevel
            }

            // Security
            detourFunction(0x0832b411, amDongleInit);
            detourFunction(0x08329c9d, amDongleIsAvailable);
            detourFunction(0x0832a7be, amDongleUpdate);
            detourFunction(0x08329cba, amDongleIsDevelop);
            detourFunction(0x0832b2d7, amDongleUserInfoEx);
            detourFunction(0x083259cc, stubRetZero);       // amsInit
            detourFunction(0x0817a0b6, stubRetMinusOne);   // checkError
            detourFunction(0x0832acc2, amDongleDecryptEx); // Return 0
            detourFunction(0x0832a3cb, amDongleSetIv);     // Retrun 0
            patchMemoryFromString(0x082c2465, "00");
            patchMemoryFromString(0x082c2877, "00");
            patchMemoryFromString(0x082c2a16, "00");
            patchMemoryFromString(0x082c2e1f, "00");
            patchMemoryFromString(0x082c2ed8, "909090909090");

            patchMemoryFromString(0x080de537, "909090909090");

            // Security Board
            amDipswContextAddr = (void *)0x0a7c2f68;
            detourFunction(0x08329a30, amDipswInit);
            detourFunction(0x08329ab4, amDipswExit);
            detourFunction(0x08329b29, amDipswGetData);
            detourFunction(0x08329b9f, amDipswSetLed);

            // Networking
            detourFunction(0x08332bc6, stubRetZero); // amOsinfoModifyNetworkAdr
            detourFunction(0x08332bab, stubRetZero); // amOsinfoModifyNetworkProperty

            // While we can't get into the test menu, immidiately return from the
            // call to clSteerErrorDisp::run that complains about the calibration
            // values.
            patchMemoryFromString(0x080ebe20, "C3");
            // Fixes Black screen after finishing the race
            patchMemoryFromString(0x081260f0, "C3");

            // Shader patching
            cacheModedShaderFiles();
            detourFunction(0x0807a9dc, gl_XGetProcAddressARB);

            // Set IPs
            hummerSetIPs(0x09c435b0);

            // Forces FFB command output
            if (getConfig()->emulateDriveboard)
                detourFunction(0x080d1348, stubRetZero);
        }
        break;
        case INITIALD_4_EXP_SBNK_REVB:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d93b70, 2);                      // amBackupDebugLevel
                setVariable(0x08d93b80, 2);                      // amCreditDebugLevel
                setVariable(0x08d93dd8, 2);                      // amDipswDebugLevel
                setVariable(0x08d93ddc, 2);                      // amDongleDebugLevel
                setVariable(0x08d93de0, 2);                      // amEepromDebugLevel
                setVariable(0x08d93de4, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d93de8, 2);                      // amJvsDebugLevel
                setVariable(0x08d93dec, 2);                      // amLibDebugLevel
                setVariable(0x08d93df0, 2);                      // amMiscDebugLevel
                setVariable(0x08d93df8, 2);                      // amSysDataDebugLevel
                setVariable(0x08d93e00, 2);                      // bcLibDebugLevel
                setVariable(0x08d93df4, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d93e04, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x0854a778, _putConsoleSeparate); // Debug Messages (crashes game)
            }
            // Security
            detourFunction(0x0870ee36, amDongleInit);
            detourFunction(0x0870d881, amDongleIsAvailable);
            detourFunction(0x0870e2e5, amDongleUpdate);
            detourFunction(0x0870ecfd, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x087c0a61, 4); // Gets gameID from the ELF

            // Fixes
            amDipswContextAddr = (void *)0x08dc2d08;
            detourFunction(0x0870d614, amDipswInit);
            detourFunction(0x0870d698, amDipswExit);
            detourFunction(0x0870d70d, amDipswGetData);
            detourFunction(0x0870d784, stubRetZero); // amDipswSetLed
            detourFunction(0x0822fdde, stubRetOne);  // isEthLinkUp
            // patchMemory(0x082ddfcd, "e954010000");   // tickWaitDHCP
            patchMemoryFromString(0x082df619, "eb60"); // tickInitAddress
            detourFunction(0x0821a1fa, stubRetOne);    // Skip Kickback initialization
            setVariable(0x0857f0e9, 0x000126e9);       // Avoid Full Screen set from Game
            patchMemoryFromString(0x087bc56c, "ab");   // Skips initialization

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08078860, gl_MultiTexCoord2fARB);
                detourFunction(0x080788d0, gl_Color4ub);
                detourFunction(0x08078b00, gl_Vertex3f);
                detourFunction(0x08079200, gl_TexCoord2f);
                detourFunction(0x080792a0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x0856e843, "31C090"); // cgCreateProgram args argument to 0;
                cacheModedShaderFiles();
                detourFunction(0x08079730, gl_XGetProcAddressARB);
                detourFunction(0x080794d0, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x08078f80, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x08549c10, "9090");
            }
            detourFunction(0x08264e7a, stubRetOne); // isExistNewerSource (forces shader recompilation)

            if ((getConfig()->enableNetworkPatches || lanLinkCabinet()) && strcmp(getConfig()->idIpSeat1, "") != 0 && strcmp(getConfig()->idIpSeat2, "") != 0)
            {
                uint32_t ipSeat1, ipSeat2;
                if (inet_pton(AF_INET, getConfig()->idIpSeat1, &ipSeat1) != 1 || inet_pton(AF_INET, getConfig()->idIpSeat2, &ipSeat2) != 1)
                {
                    printf("Check the IP addresses for ID games in the config file.\n");
                    exit(1);
                }
                setVariable(0x08235a4d, 0x7f000001); // 127.0.0.1
                setVariable(0x08235a5d, ipSeat1);
                setVariable(0x08235a55, ipSeat2);
            }

            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0820716e, "48d479"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_4_EXP_SBNK_REVC:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d93b70, 2);                      // amBackupDebugLevel
                setVariable(0x08d93b80, 2);                      // amCreditDebugLevel
                setVariable(0x08d93dd8, 2);                      // amDipswDebugLevel
                setVariable(0x08d93ddc, 2);                      // amDongleDebugLevel
                setVariable(0x08d93de0, 2);                      // amEepromDebugLevel
                setVariable(0x08d93de4, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d93de8, 2);                      // amJvsDebugLevel
                setVariable(0x08d93dec, 2);                      // amLibDebugLevel
                setVariable(0x08d93df0, 2);                      // amMiscDebugLevel
                setVariable(0x08d93df8, 2);                      // amSysDataDebugLevel
                setVariable(0x08d93e00, 2);                      // bcLibDebugLevel
                setVariable(0x08d93df4, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d93e04, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x0854a4f8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x0870ebb6, amDongleInit);
            detourFunction(0x0870d601, amDongleIsAvailable);
            detourFunction(0x0870e065, amDongleUpdate);
            detourFunction(0x0870ea7d, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x08337197, 4); // Gets gameID from the ELF

            // Fixes
            amDipswContextAddr = (void *)0x08dc2d08;
            detourFunction(0x0870d394, amDipswInit);
            detourFunction(0x0870d418, amDipswExit);
            detourFunction(0x0870d48d, amDipswGetData);
            detourFunction(0x0870d504, stubRetZero); // amDipswSetLed
            detourFunction(0x0822feae, stubRetOne);  // isEthLinkUp
            // patchMemory(0x082dde0d, "e954010000");   // tickWaitDHCP
            patchMemoryFromString(0x082df459, "eb60"); // tickInitAddress
            detourFunction(0x0821a2aa, stubRetOne);    // Skip Kickback initialization
            setVariable(0x0857ee69, 0x000126e9);       // Avoid Full Screen set from Game
            patchMemoryFromString(0x087bc2ec, "eb");   // Skips initialization

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08078860, gl_MultiTexCoord2fARB);
                detourFunction(0x080788d0, gl_Color4ub);
                detourFunction(0x08078b00, gl_Vertex3f);
                detourFunction(0x08079200, gl_TexCoord2f);
                detourFunction(0x080792a0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x085700d3, "31C090"); // cgCreateProgram args argument to 0;
                cacheModedShaderFiles();
                detourFunction(0x08079730, gl_XGetProcAddressARB);
                detourFunction(0x080794d0, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x08078f80, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x0854b4a0, "9090");
            }
            detourFunction(0x08264f62, stubRetOne); // isExistNewerSource (forces shader recompilation)

            if ((getConfig()->enableNetworkPatches || lanLinkCabinet()) && strcmp(getConfig()->idIpSeat1, "") != 0 && strcmp(getConfig()->idIpSeat2, "") != 0)
            {
                uint32_t ipSeat1, ipSeat2;
                if (inet_pton(AF_INET, getConfig()->idIpSeat1, &ipSeat1) != 1 || inet_pton(AF_INET, getConfig()->idIpSeat2, &ipSeat2) != 1)
                {
                    printf("Check the IP addresses for ID games in the config file.\n");
                    exit(1);
                }
                setVariable(0x08235b1d, 0x7f000001); // 127.0.0.1
                setVariable(0x08235b2d, ipSeat1);
                setVariable(0x08235b25, ipSeat2);
            }

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0820722e, "c8d179"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_4_EXP_SBNK_REVD:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d972d0, 2);                      // amBackupDebugLevel
                setVariable(0x08d972e0, 2);                      // amCreditDebugLevel
                setVariable(0x08d97538, 2);                      // amDipswDebugLevel
                setVariable(0x08d9753c, 2);                      // amDongleDebugLevel
                setVariable(0x08d97540, 2);                      // amEepromDebugLevel
                setVariable(0x08d97544, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d97548, 2);                      // amJvsDebugLevel
                setVariable(0x08d9754c, 2);                      // amLibDebugLevel
                setVariable(0x08d97550, 2);                      // amMiscDebugLevel
                setVariable(0x08d97554, 2);                      // amSysDataDebugLevel
                setVariable(0x08d97558, 2);                      // bcLibDebugLevel
                setVariable(0x08d97560, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d97564, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x0854c008, _putConsoleSeparate); // Debug Messages (crashes game)
            }
            // Security
            detourFunction(0x087106e6, amDongleInit);
            detourFunction(0x0870f131, amDongleIsAvailable);
            detourFunction(0x0870fb95, amDongleUpdate);
            detourFunction(0x087105ad, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x08338ce7, 4); // Gets gameID from the ELF

            // Fixes
            amDipswContextAddr = (void *)0x08dc6928;
            detourFunction(0x0870eec4, amDipswInit);
            detourFunction(0x0870ef48, amDipswExit);
            detourFunction(0x0870efbd, amDipswGetData);
            detourFunction(0x0870f034, stubRetZero);         // amDipswSetLed
            detourFunction(0x08230fde, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082df87d, "e954010000"); // tickWaitDHCP
            patchMemoryFromString(0x082e0ec9, "eb60");       // tickInitAddress
            detourFunction(0x0821b3ea, stubRetOne);          // Skip Kickback initialization
            setVariable(0x08580979, 0x000126e9);             // Avoid Full Screen set from Game
            patchMemoryFromString(0x087beb6c, "5b");         // Skips initialization
            detourFunction(0x0833601c, stubRetZero);         // doesNeedRollerCleaning
            detourFunction(0x08336038, stubRetZero);         // doesNeedStockerCleaning

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x080788ec, gl_MultiTexCoord2fARB);
                detourFunction(0x0807895c, gl_Color4ub);
                detourFunction(0x08078b8c, gl_Vertex3f);
                detourFunction(0x0807928c, gl_TexCoord2f);
                detourFunction(0x0807932c, cg_GLIsProfileSupported);
                patchMemoryFromString(0x085700d3, "31C090"); // cgCreateProgram args argument to 0;
                cacheModedShaderFiles();
                detourFunction(0x080797dc, gl_XGetProcAddressARB);
                detourFunction(0x0807955c, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807900c, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x0854b4a0, "9090");
            }
            detourFunction(0x08266098, stubRetOne); // isExistNewerSource (forces shader recompilation)

            if ((getConfig()->enableNetworkPatches || lanLinkCabinet()) && strcmp(getConfig()->idIpSeat1, "") != 0 && strcmp(getConfig()->idIpSeat2, "") != 0)
            {
                uint32_t ipSeat1, ipSeat2;
                if (inet_pton(AF_INET, getConfig()->idIpSeat1, &ipSeat1) != 1 || inet_pton(AF_INET, getConfig()->idIpSeat2, &ipSeat2) != 1)
                {
                    printf("Check the IP addresses for ID games in the config file.\n");
                    exit(1);
                }
                setVariable(0x08236c4d, 0x7f000001); // 127.0.0.1
                setVariable(0x08236c5d, ipSeat1);
                setVariable(0x08236c55, ipSeat2);
            }

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x082082e8, "88fa79"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_4_SBML_REVA:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d71470, 2);                      // amBackupDebugLevel
                setVariable(0x08d71480, 2);                      // amCreditDebugLevel
                setVariable(0x08d716d8, 2);                      // amDipswDebugLevel
                setVariable(0x08d716dc, 2);                      // amDongleDebugLevel
                setVariable(0x08d716e0, 2);                      // amEepromDebugLevel
                setVariable(0x08d716e4, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d716e8, 2);                      // amJvsDebugLevel
                setVariable(0x08d716ec, 2);                      // amLibDebugLevel
                setVariable(0x08d716f0, 2);                      // amMiscDebugLevel
                setVariable(0x08d716f8, 2);                      // amSysDataDebugLevel
                setVariable(0x08d71700, 2);                      // bcLibDebugLevel
                setVariable(0x08d716f4, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d71704, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08524c88, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x086e20fa, amDongleInit);
            detourFunction(0x086e0b45, amDongleIsAvailable);
            detourFunction(0x086e15a9, amDongleUpdate);
            detourFunction(0x086e1fc1, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x8318835, 4); // Gets gameID from the ELF
            //  Fixes
            amDipswContextAddr = (void *)0x08da0628; // Address of amDipswContext
            detourFunction(0x086e08d8, amDipswInit);
            detourFunction(0x086e095c, amDipswExit);
            detourFunction(0x086e09d1, amDipswGetData);
            detourFunction(0x086e0a48, amDipswSetLed); // amDipswSetLED

            detourFunction(0x0821e52c, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082cb222, "c0270900");   // tickInitStoreNetwork
            patchMemoryFromString(0x082cb4e9, "e950010000"); // tickWaitDHCP
            patchMemoryFromString(0x082ccc68, "eb");         // Skip Kickback initialization
            patchMemoryFromString(0x08799acc, "62");         // Skips initialization
            patchMemoryFromString(0x08799adc, "df");         // Skips initialization
            setVariable(0x085593c9, 0x000126e9);             // Avoid Full Screen set from Game

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08078980, gl_MultiTexCoord2fARB);
                detourFunction(0x080789f0, gl_Color4ub);
                detourFunction(0x08078c10, gl_Vertex3f);
                detourFunction(0x08079330, gl_TexCoord2f);
                detourFunction(0x080793d0, cg_GLIsProfileSupported);
                cacheModedShaderFiles();
                detourFunction(0x08079870, gl_XGetProcAddressARB);
                detourFunction(0x08079600, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x080790b0, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x085241ea, "9090");
            }
            patchMemoryFromString(0x08548cb3, "31C090"); // cgCreateProgram args argument to 0;
            detourFunction(0x0825637a, stubRetOne);      // isExistNewerSource (forces shader recompilation)

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x081f1e27, "28c777"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = true;
            }
        }
        break;
        case INITIALD_4_SBML_REVB:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d71750, 2);                      // amBackupDebugLevel
                setVariable(0x08d71760, 2);                      // amCreditDebugLevel
                setVariable(0x08d719b8, 2);                      // amDipswDebugLevel
                setVariable(0x08d719bc, 2);                      // amDongleDebugLevel
                setVariable(0x08d719c0, 2);                      // amEepromDebugLevel
                setVariable(0x08d719c4, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d719c8, 2);                      // amJvsDebugLevel
                setVariable(0x08d719cc, 2);                      // amLibDebugLevel
                setVariable(0x08d719d0, 2);                      // amMiscDebugLevel
                setVariable(0x08d719d8, 2);                      // amSysDataDebugLevel
                setVariable(0x08d719e0, 2);                      // bcLibDebugLevel
                setVariable(0x08d719d4, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d719e4, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08524ec8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x086e2336, amDongleInit);
            detourFunction(0x086e0d81, amDongleIsAvailable);
            detourFunction(0x086e17e5, amDongleUpdate);
            detourFunction(0x086e21fd, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x08318a45, 4); // Gets gameID from the ELF
            //  Fixes
            amDipswContextAddr = (void *)0x08da0908; // Address of amDipswContext
            detourFunction(0x086e0b14, amDipswInit);
            detourFunction(0x086e0b98, amDipswExit);
            detourFunction(0x086e0c0d, amDipswGetData);
            detourFunction(0x086e0c84, amDipswSetLed); // amDipswSetLED

            detourFunction(0x0821e6dc, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082cb412, "c0270900");   // tickInitStoreNetwork
            patchMemoryFromString(0x082cb6d9, "e950010000"); // tickWaitDHCP
            patchMemoryFromString(0x082cb6bf, "e96a010000"); // tickWaitDHCP: its success, before the backup record's DHCP bit
            patchMemoryFromString(0x082cce58, "EB");         // Skip Kickback initialization
            patchMemoryFromString(0x08799d8c, "52");         // Skips initialization
            patchMemoryFromString(0x08799d9c, "cf");         // Skips initialization
            setVariable(0x08559609, 0x000126e9);             // Avoid Full Screen set from Game

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x080789a4, gl_MultiTexCoord2fARB);
                detourFunction(0x08078a14, gl_Color4ub);
                detourFunction(0x08078c34, gl_Vertex3f);
                detourFunction(0x08079354, gl_TexCoord2f);
                detourFunction(0x080793f4, cg_GLIsProfileSupported);
                cacheModedShaderFiles();
                detourFunction(0x08079894, gl_XGetProcAddressARB);
                detourFunction(0x08079624, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x080790d4, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x0852442a, "9090");
            }

            patchMemoryFromString(0x08548ef3, "31C090"); // cgCreateProgram args argument to 0;
            detourFunction(0x0825653a, stubRetOne);      // isExistNewerSource (forces shader recompilation)

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x081f1f67, "e8c977"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = true;
            }
        }
        break;
        case INITIALD_4_SBML_REVC:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d7c8f0, 2);                      // amBackupDebugLevel
                setVariable(0x08d7c900, 2);                      // amCreditDebugLevel
                setVariable(0x08d7cb58, 2);                      // amDipswDebugLevel
                setVariable(0x08d7cb5c, 2);                      // amDongleDebugLevel
                setVariable(0x08d7cb60, 2);                      // amEepromDebugLevel
                setVariable(0x08d7cb64, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d7cb68, 2);                      // amJvsDebugLevel
                setVariable(0x08d7cb6c, 2);                      // amLibDebugLevel
                setVariable(0x08d7cb70, 2);                      // amMiscDebugLevel
                setVariable(0x08d7cb78, 2);                      // amSysDataDebugLevel
                setVariable(0x08d7cb80, 2);                      // bcLibDebugLevel
                setVariable(0x08d7cb74, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d7cb84, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x0852d738, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x086eabd6, amDongleInit);
            detourFunction(0x086e9621, amDongleIsAvailable);
            detourFunction(0x086ea085, amDongleUpdate);
            detourFunction(0x086eaa9d, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x08795338, 4); // Gets gameID from the ELF
            //  Fixes
            amDipswContextAddr = (void *)0x08dabaa8; // Address of amDipswContext
            detourFunction(0x086e93b4, amDipswInit);
            detourFunction(0x086e9438, amDipswExit);
            detourFunction(0x086e94ad, amDipswGetData);
            detourFunction(0x086e9524, amDipswSetLed); // amDipswSetLED

            detourFunction(0x0821f0dc, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082cfe42, "c0270900");   // tickInitStoreNetwork
            patchMemoryFromString(0x082d0109, "e950010000"); // tickWaitDHCP
            patchMemoryFromString(0x082d1888, "EB");         // Skip Kickback initialization
            patchMemoryFromString(0x087a2eec, "82");         // Skips initialization
            patchMemoryFromString(0x087a2efc, "ff");         // Skips initialization
            setVariable(0x08561e79, 0x000126e9);             // Avoid Full Screen set from Game

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x080789a4, gl_MultiTexCoord2fARB);
                detourFunction(0x08078a14, gl_Color4ub);
                detourFunction(0x08078c34, gl_Vertex3f);
                detourFunction(0x08079354, gl_TexCoord2f);
                detourFunction(0x080793f4, cg_GLIsProfileSupported);
                cacheModedShaderFiles();
                detourFunction(0x08079894, gl_XGetProcAddressARB);
                detourFunction(0x08079624, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x080790d4, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x0852cc9a, "9090");
            }
            patchMemoryFromString(0x08551763, "31C090"); // cgCreateProgram args argument to 0;
            detourFunction(0x08256ff4, stubRetOne);      // isExistNewerSource (forces shader recompilation)

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x081f27be, "485278"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_4_SBML_REVD:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08d798b0, 2);                      // amBackupDebugLevel
                setVariable(0x08d798c0, 2);                      // amCreditDebugLevel
                setVariable(0x08d79b18, 2);                      // amDipswDebugLevel
                setVariable(0x08d79b1c, 2);                      // amDongleDebugLevel
                setVariable(0x08d79b20, 2);                      // amEepromDebugLevel
                setVariable(0x08d79b24, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08d79b28, 2);                      // amJvsDebugLevel
                setVariable(0x08d79b2c, 2);                      // amLibDebugLevel
                setVariable(0x08d79b30, 2);                      // amMiscDebugLevel
                setVariable(0x08d79b38, 2);                      // amSysDataDebugLevel
                setVariable(0x08d79b40, 2);                      // bcLibDebugLevel
                setVariable(0x08d79b34, 2);                      // amOsinfoDebugLevel
                setVariable(0x08d79b44, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x0852add8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x086e8276, amDongleInit);
            detourFunction(0x086e6cc1, amDongleIsAvailable);
            detourFunction(0x086e7725, amDongleUpdate);
            detourFunction(0x086e813d, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x087929d8, 4); // Gets gameID from the ELF
            //  Fixes
            amDipswContextAddr = (void *)0x08da8a68; // Address of amDipswContext
            detourFunction(0x086e6a54, amDipswInit);
            detourFunction(0x086e6ad8, amDipswExit);
            detourFunction(0x086e6b4d, amDipswGetData);
            detourFunction(0x086e6bc4, amDipswSetLed); // amDipswSetLED

            detourFunction(0x0821f5cc, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082cd3b2, "c0270900");   // tickInitStoreNetwork
            patchMemoryFromString(0x082cd679, "e950010000"); // tickWaitDHCP
            patchMemoryFromString(0x082cedf8, "EB");         // Skip Kickback initialization
            patchMemoryFromString(0x087a024c, "f2");         // Skips initialization
            patchMemoryFromString(0x087a025c, "6f");         // Skips initialization
            setVariable(0x0855f519, 0x000126e9);             // Avoid Full Screen set from Game

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x080789a4, gl_MultiTexCoord2fARB);
                detourFunction(0x08078a14, gl_Color4ub);
                detourFunction(0x08078c34, gl_Vertex3f);
                detourFunction(0x08079354, gl_TexCoord2f);
                detourFunction(0x080793f4, cg_GLIsProfileSupported);
                cacheModedShaderFiles();
                detourFunction(0x08079894, gl_XGetProcAddressARB);
                detourFunction(0x08079624, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x080790d4, gl_ProgramStringARB);
                // #ifdef __linux__
                //                 else
                //                     patchMemoryFromString(0x0852a33a, "9090");
                // #endif
            }
            patchMemoryFromString(0x0854ee03, "31C090"); // cgCreateProgram args argument to 0;
            detourFunction(0x08257470, stubRetOne);      // isExistNewerSource (forces shader recompilation)

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x081f2c2e, "e82878"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_4_SBML_SERVERBOX:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x0834af58, 2);          // amBackupDebugLevel
                setVariable(0x0834af60, 2);          // amCreditDebugLevel
                setVariable(0x0834b1b8, 2);          // amDipswDebugLevel
                setVariable(0x0834b1bc, 2);          // amDongleDebugLevel
                setVariable(0x0834b1c0, 2);          // amEepromDebugLevel
                setVariable(0x0834b1c4, 2);          // amHwmonitorDebugLevel
                setVariable(0x0834b1c8, 2);          // amJvsDebugLevel
                setVariable(0x0834b1cc, 2);          // amLibDebugLevel
                setVariable(0x0834b1d0, 2);          // amMiscDebugLevel
                setVariable(0x0834b1d8, 2);          // amSysDataDebugLevel
                setVariable(0x0834b1e0, 2);          // bcLibDebugLevel
                setVariable(0x0834b1d4, 2);          // amOsinfoDebugLevel
                setVariable(0x0834b124, 0x0FFFFFFF); // s_logMask
                // detourFunction(0x0852add8, _putConsoleSeparate); // Debug Messages
            }
            setVariable(0x0834b1d4, 2); // amOsinfoDebugLevel
            // Security
            detourFunction(0x080fc38a, amDongleInit);
            detourFunction(0x080fadd5, amDongleIsAvailable);
            detourFunction(0x080fb839, amDongleUpdate);
            detourFunction(0x080fc251, amDongleUserInfoEx);
            detourFunction(0x080fbd3e, stubRetOne); // amDongleDecryptEx
            // detourFunction(0x0810240e, stubRetZero); // SetIpAddressEth0Ex
            // memcpy(elfID, (void *)0x087929d8, 4); // Gets gameID from the ELF
            //   Fixes
            amDipswContextAddr = (void *)0x08352e88; // Address of amDipswContext
            detourFunction(0x080fab68, amDipswInit);
            detourFunction(0x080fabec, amDipswExit);
            detourFunction(0x080fac61, amDipswGetData);
            detourFunction(0x080facd8, amDipswSetLed); // amDipswSetLED

            // detourFunction(0x081033ed, amOsinfoGetNetworkProperty); // amOsinfoGetNetworkPropertyEth0
            // detourFunction(0x08103962, amOsinfoGetNetworkProperty); // amOsinfoGetNetworkProperty
            // detourFunction(0x08102176, amOsinfoGetDhcpStatusEth0Ex); //
            detourFunction(0x0807f6de, stubRetOne); // is interface up?
            // detourFunction(0x0807f60c, getIPAddress); // got IP Address?
            patchMemoryFromString(0x0807fa1b, "e93b020000"); // skip network check

            // detourFunction(0x08114034, stubRetThree); // altrServer()
            //            detourFunction(0x0807f37e, getHostByName);
            // patchMemoryFromString(0x0807fe5a, "e9e9000000"); // Skip network setup
        }
        break;
        case INITIALD_4_SBML_REVG:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08dde130, 2);                      // amBackupDebugLevel
                setVariable(0x08dde140, 2);                      // amCreditDebugLevel
                setVariable(0x08dde398, 2);                      // amDipswDebugLevel
                setVariable(0x08dde39c, 2);                      // amDongleDebugLevel
                setVariable(0x08dde3a0, 2);                      // amEepromDebugLevel
                setVariable(0x08dde3a4, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08dde3a8, 2);                      // amJvsDebugLevel
                setVariable(0x08dde3ac, 2);                      // amLibDebugLevel
                setVariable(0x08dde3b0, 2);                      // amMiscDebugLevel
                setVariable(0x08dde3b8, 2);                      // amSysDataDebugLevel
                setVariable(0x08dde3c0, 2);                      // bcLibDebugLevel
                setVariable(0x08dde3b4, 2);                      // amOsinfoDebugLevel
                setVariable(0x08dde3c4, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08564ea8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x0872c8d6, amDongleInit);
            detourFunction(0x0872b321, amDongleIsAvailable);
            detourFunction(0x0872bd85, amDongleUpdate);
            detourFunction(0x0872c79d, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x087da56c, 4); // Gets gameID from the ELF
            //  Fixes
            amDipswContextAddr = (void *)0x08e0d7a8; // Address of amDipswContext
            detourFunction(0x0872b0b4, amDipswInit);
            detourFunction(0x0872b138, amDipswExit);
            detourFunction(0x0872b1ad, amDipswGetData);
            detourFunction(0x0872b224, amDipswSetLed); // amDipswSetLED

            detourFunction(0x0823813a, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082f4396, "c0270900");   // tickInitStoreNetwork
            patchMemoryFromString(0x082f4efb, "e94d010000"); // tickWaitDHCP
            patchMemoryFromString(0x082f6d5b, "EB");         // Skip Kickback initialization
            patchMemoryFromString(0x087e9eac, "c2");         // Skips initialization
            patchMemoryFromString(0x087e9ebc, "3f36");       // Skips initialization
            setVariable(0x08599819, 0x000126e9);             // Avoid Full Screen set from Game

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a298, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a308, gl_Color4ub);
                detourFunction(0x0807a538, gl_Vertex3f);
                detourFunction(0x0807ac48, gl_TexCoord2f);
                detourFunction(0x0807ace8, cg_GLIsProfileSupported);
                cacheModedShaderFiles();
                detourFunction(0x0807b1b8, gl_XGetProcAddressARB);
                detourFunction(0x0807af28, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807a9c8, gl_ProgramStringARB);
                // else
                //     patchMemoryFromString(0x08564340, "9090");
            }
            patchMemoryFromString(0x08588f73, "31C090"); // cgCreateProgram args argument to 0;
            detourFunction(0x08271cec, stubRetOne);      // isExistNewerSource (forces shader recompilation)

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0820a911, "a8a07c"); // RealCard --> FileCard
                patchMemoryFromString(0x081909a3, "eb");     // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1828;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_4_SBML_REVZ:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08dde130, 2);                      // amBackupDebugLevel
                setVariable(0x08dde140, 2);                      // amCreditDebugLevel
                setVariable(0x08dde398, 2);                      // amDipswDebugLevel
                setVariable(0x08dde39c, 2);                      // amDongleDebugLevel
                setVariable(0x08dde3a0, 2);                      // amEepromDebugLevel
                setVariable(0x08dde3a4, 2);                      // amHwmonitorDebugLevel
                setVariable(0x08dde3a8, 2);                      // amJvsDebugLevel
                setVariable(0x08dde3ac, 2);                      // amLibDebugLevel
                setVariable(0x08dde3b0, 2);                      // amMiscDebugLevel
                setVariable(0x08dde3b8, 2);                      // amSysDataDebugLevel
                setVariable(0x08dde3c0, 2);                      // bcLibDebugLevel
                setVariable(0x08dde3b4, 2);                      // amOsinfoDebugLevel
                setVariable(0x08dde3c4, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08565798, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x0872d1c6, amDongleInit);
            detourFunction(0x0872bc11, amDongleIsAvailable);
            detourFunction(0x0872c675, amDongleUpdate);
            detourFunction(0x0872d08d, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x08350223, 4); // Gets gameID from the ELF
            //  Fixes
            amDipswContextAddr = (void *)0x08e0d7a8; // Address of amDipswContext
            detourFunction(0x0872b9a4, amDipswInit);
            detourFunction(0x0872ba28, amDipswExit);
            detourFunction(0x0872ba9d, amDipswGetData);
            detourFunction(0x0872bb14, amDipswSetLed); // amDipswSetLED

            detourFunction(0x0823809a, stubRetOne);          // isEthLinkUp
            patchMemoryFromString(0x082f4346, "c0270900");   // tickInitStoreNetwork
            patchMemoryFromString(0x082f4eab, "e950010000"); // tickWaitDHCP
            patchMemoryFromString(0x082f6d0b, "EB");         // Skip Kickback initialization
            patchMemoryFromString(0x087ea78c, "72");         // Skips initialization
            patchMemoryFromString(0x087ea79c, "ef");         // Skips initialization
            setVariable(0x0859a109, 0x000126e9);             // Avoid Full Screen set from Game

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a298, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a308, gl_Color4ub);
                detourFunction(0x0807a538, gl_Vertex3f);
                detourFunction(0x0807ac48, gl_TexCoord2f);
                detourFunction(0x0807ace8, cg_GLIsProfileSupported);
                // patchMemoryFromString(0x08564c30, "9090");
                cacheModedShaderFiles();
                detourFunction(0x0807b1b8, gl_XGetProcAddressARB);
                detourFunction(0x0807af28, gl_ProgramParameters4fvNV);
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807a9c8, gl_ProgramStringARB);
            }
            patchMemoryFromString(0x08589863, "31C090"); // cgCreateProgram args argument to 0;
            detourFunction(0x08271c6e, stubRetOne);      // isExistNewerSource (forces shader recompilation)

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0820a921, "88a9"); // RealCard --> FileCard
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1824;
                idTwoDigitsCardCount = true;
            }
        }
        break;
        case INITIALD_5_EXP_SBRY:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x093a93f0, 2);                      // amBackupDebugLevel
                setVariable(0x093a9400, 2);                      // amCreditDebugLevel
                setVariable(0x093a9658, 2);                      // amDipswDebugLevel
                setVariable(0x093a965c, 2);                      // amDongleDebugLevel
                setVariable(0x093a9660, 2);                      // amEepromDebugLevel
                setVariable(0x093a9664, 2);                      // amHwmonitorDebugLevel
                setVariable(0x093a9668, 2);                      // amJvsDebugLevel
                setVariable(0x093a966c, 2);                      // amLibDebugLevel
                setVariable(0x093a9670, 2);                      // amMiscDebugLevel
                setVariable(0x093a9678, 2);                      // amSysDataDebugLevel
                setVariable(0x093a9680, 2);                      // bcLibDebugLevel
                setVariable(0x093a9674, 2);                      // amOsinfoDebugLevel
                setVariable(0x093a9684, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08745e28, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x08911dca, amDongleInit);
            detourFunction(0x08910815, amDongleIsAvailable);
            detourFunction(0x08911279, amDongleUpdate);
            detourFunction(0x08911c91, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x084e2407, 4); // Get gameID from the ELF
            // Fixes
            amDipswContextAddr = (void *)0x093d94c8;
            detourFunction(0x089105a8, amDipswInit);
            detourFunction(0x0891062c, amDipswExit);
            detourFunction(0x089106a1, amDipswGetData);
            detourFunction(0x08910718, amDipswSetLed);         // amDipswSetLed
            detourFunction(0x08322248, stubRetOne);            // isEthLinkUp
            detourFunction(0x083084a2, stubRetOne);            // Skip Kickback initialization
            patchMemoryFromString(0x084429d9, "eb60");         // tickInitAddress
            patchMemoryFromString(0x0843fb34, "C0270900");     // tickInitStoreNetwork
            detourFunction(0x084deddc, stubRetZero);           // doesNeedRollerCleaning
            detourFunction(0x084dedf8, stubRetZero);           // doesNeedStockerCleaning
            patchMemoryFromString(0x0843f5ad, "c7c300030000"); // Moves Initializing text
            patchMemoryFromString(0x089e314c, "47f3");         // Skips initialization
            patchMemoryFromString(0x08789a49, "e92601000090"); // Prevents Full Screen set from the game

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a3f0, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a470, gl_Color4ub);
                detourFunction(0x0807a6b0, gl_Vertex3f);
                detourFunction(0x0807ae10, gl_TexCoord2f);
                detourFunction(0x0807aed0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x087450ef, "9090");
                cacheModedShaderFiles();
                // For ATI
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807ab70, gl_ProgramStringARB);
            }
#ifdef _WIN32
            if (GPUVendor != NVIDIA_GPU && GPUVendor != AMD_GPU)
                detourFunction(0x0807b370, gl_XGetProcAddressARB);
#else
            detourFunction(0x0807b370, gl_XGetProcAddressARB);
#endif

            detourFunction(0x08389544, stubRetOne);  // isExistNewerSource
            patchMemoryFromString(0x08744f2e, "00"); // Fix cutscenes

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0828573a, "489c9b"); // RealCard --> FileCard
                patchMemoryFromString(0x081cf8c3, "eb");     // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1354;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_5_EXP20_SBTS:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x093f6fa0, 2);                      // amBackupDebugLevel
                setVariable(0x093f6fc0, 2);                      // amCreditDebugLevel
                setVariable(0x093f7218, 2);                      // amDipswDebugLevel
                setVariable(0x093f721c, 2);                      // amDongleDebugLevel
                setVariable(0x093f7220, 2);                      // amEepromDebugLevel
                setVariable(0x093f7224, 2);                      // amHwmonitorDebugLevel
                setVariable(0x093f7228, 2);                      // amJvsDebugLevel
                setVariable(0x093f722c, 2);                      // amLibDebugLevel
                setVariable(0x093f7230, 2);                      // amMiscDebugLevel
                setVariable(0x093f7238, 2);                      // amSysDataDebugLevel
                setVariable(0x093f7240, 2);                      // bcLibDebugLevel
                setVariable(0x093f7234, 2);                      // amOsinfoDebugLevel
                setVariable(0x093f7244, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08762978, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x0893dd25, amDongleInit);
            detourFunction(0x0893c5b1, amDongleIsAvailable);
            detourFunction(0x0893d0d2, amDongleUpdate);
            detourFunction(0x0893dbeb, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x084fdec2, 4);    // Get gameID from the ELF
            patchMemoryFromString(0x084fde9c, "00"); // Patch KEYCHECK
            // Fixes
            amDipswContextAddr = (void *)0x09427128;
            detourFunction(0x0893c344, amDipswInit);
            detourFunction(0x0893c3c8, amDipswExit);
            detourFunction(0x0893c43d, amDipswGetData);
            detourFunction(0x0893c4b3, amDipswSetLed);         // amDipswSetLed
            detourFunction(0x0832fca6, stubRetOne);            // isEthLinkUp
            patchMemoryFromString(0x08456348, "e991000000");   // tickWaitDHCP
            patchMemoryFromString(0x0845843b, "eb60");         // tickInitAddress
            patchMemoryFromString(0x08455584, "C0270900");     // tickInitStoreNetwork
            detourFunction(0x08943eb6, stubRetZero);           // amOsinfoExecDhcpNic
            detourFunction(0x085135e0, stubRetOne);            // isUseServerBox: online, ArcServer answers ALL.Net and INID
            patchMemoryFromString(0x084592be, "30B5E3");       // seqInitWheel
            detourFunction(0x084fa3ae, stubRetZero);           // doesNeedRollerCleaning
            detourFunction(0x084fa3ca, stubRetZero);           // doesNeedStockerCleaning
            patchMemoryFromString(0x08455001, "c7c300030000"); // Moves Initializing text
            patchMemoryFromString(0x08513a10, "00");           // Network init just once
            patchMemoryFromString(0x08a0f78c, "95");           // Skips initialization
            patchMemoryFromString(0x087a6599, "e92601000090"); // Prevents Full Screen set from the game *

            // amsInit
            detourFunction(0x089382e0, stubRetZero); // Eliminates amsInit Function

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a6c0, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a740, gl_Color4ub);
                detourFunction(0x0807a990, gl_Vertex3f);
                detourFunction(0x0807b130, gl_TexCoord2f);
                detourFunction(0x0807b1f0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x08761c3f, "9090");
                cacheModedShaderFiles();
                // For ATI
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807ae60, gl_ProgramStringARB);
            }

#ifdef _WIN32
            if (GPUVendor != NVIDIA_GPU && GPUVendor != AMD_GPU)
                detourFunction(0x0807b6c0, gl_XGetProcAddressARB);
#else
            detourFunction(0x0807b6c0, gl_XGetProcAddressARB);
#endif

            detourFunction(0x08397224, stubRetOne);  // isExistNewerSource
            patchMemoryFromString(0x08761a7e, "00"); // Fix cutscenes

            if ((getConfig()->enableNetworkPatches || lanLinkCabinet()) && strcmp(getConfig()->idIpSeat1, "") != 0 && strcmp(getConfig()->idIpSeat2, "") != 0)
            {
                uint32_t ipSeat1, ipSeat2;
                if (inet_pton(AF_INET, getConfig()->idIpSeat1, &ipSeat1) != 1 || inet_pton(AF_INET, getConfig()->idIpSeat2, &ipSeat2) != 1)
                {
                    printf("Check the IP addresses for ID games in the config file.\n");
                    exit(1);
                }
                setVariable(0x0833e2e3, ipSeat1);
                setVariable(0x0833e2db, ipSeat2);
            }

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x082923ad, "48519e"); // RealCard --> FileCard 089e5144
                patchMemoryFromString(0x081d6ae3, "eb");     // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1354;
                idTwoDigitsCardCount = false;
            }
            if (getConfig()->id5ChineseLanguage)
            {
                securityBoardSetDipSwitch(1, 1);
                securityBoardSetDipSwitch(2, 1);
            }
        }
        break;
        case INITIALD_5_EXP20_SBTS_REVA:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x093f6fa0, 2);                      // amBackupDebugLevel
                setVariable(0x093f6fc0, 2);                      // amCreditDebugLevel
                setVariable(0x093f7218, 2);                      // amDipswDebugLevel
                setVariable(0x093f721c, 2);                      // amDongleDebugLevel
                setVariable(0x093f7220, 2);                      // amEepromDebugLevel
                setVariable(0x093f7224, 2);                      // amHwmonitorDebugLevel
                setVariable(0x093f7228, 2);                      // amJvsDebugLevel
                setVariable(0x093f722c, 2);                      // amLibDebugLevel
                setVariable(0x093f7230, 2);                      // amMiscDebugLevel
                setVariable(0x093f7238, 2);                      // amSysDataDebugLevel
                setVariable(0x093f7240, 2);                      // bcLibDebugLevel
                setVariable(0x093f7234, 2);                      // amOsinfoDebugLevel
                setVariable(0x093f7244, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08762bc8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x0893df75, amDongleInit);
            detourFunction(0x0893c801, amDongleIsAvailable);
            detourFunction(0x0893d322, amDongleUpdate);
            detourFunction(0x0893de3b, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x084fe0f2, 4);    // Get gameID from the ELF
            patchMemoryFromString(0x084fe0cc, "00"); // Patch KEYCHECK
            // Fixes
            amDipswContextAddr = (void *)0x09427128;
            detourFunction(0x0893c594, amDipswInit);
            detourFunction(0x0893c618, amDipswExit);
            detourFunction(0x0893c68d, amDipswGetData);
            detourFunction(0x0893c703, amDipswSetLed);         // amDipswSetLed
            detourFunction(0x0832fe46, stubRetOne);            // isEthLinkUp
            patchMemoryFromString(0x084566d8, "e991000000");   // tickWaitDHCP
            patchMemoryFromString(0x084587cb, "eb60");         // tickInitAddress
            patchMemoryFromString(0x08455914, "C0270900");     // tickInitStoreNetwork
            detourFunction(0x08944106, stubRetZero);           // amOsinfoExecDhcpNic
            detourFunction(0x08513810, stubRetOne);            // isUseServerBox: online, ArcServer answers ALL.Net and INID
            patchMemoryFromString(0x0845964e, "40b3e3");       // seqInitWheel
            detourFunction(0x084fa5de, stubRetZero);           // doesNeedRollerCleaning
            detourFunction(0x084fa5fa, stubRetZero);           // doesNeedStockerCleaning
            patchMemoryFromString(0x08455391, "c7c300030000"); // Moves Initializing text
            patchMemoryFromString(0x08513c40, "00");           // Network init just once
            patchMemoryFromString(0x08a0f9cc, "25");           // Skips initialization
            patchMemoryFromString(0x087a67e9, "e92601000090"); // Prevents Full Screen set from the game

            // amsInit
            detourFunction(0x08938530, stubRetZero); // Eliminates amsInit Function

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a6c0, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a740, gl_Color4ub);
                detourFunction(0x0807a990, gl_Vertex3f);
                detourFunction(0x0807b130, gl_TexCoord2f);
                detourFunction(0x0807b1f0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x08761e8f, "9090");
                cacheModedShaderFiles();
                // For ATI
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807ae60, gl_ProgramStringARB);
            }
#ifdef _WIN32
            if (GPUVendor != NVIDIA_GPU && GPUVendor != AMD_GPU)
                detourFunction(0x0807b6c0, gl_XGetProcAddressARB);
#else
            detourFunction(0x0807b6c0, gl_XGetProcAddressARB);
#endif

            detourFunction(0x083973a4, stubRetOne);  // isExistNewerSource
            patchMemoryFromString(0x08761cce, "00"); // Fix cutscenes

            if ((getConfig()->enableNetworkPatches || lanLinkCabinet()) && strcmp(getConfig()->idIpSeat1, "") != 0 && strcmp(getConfig()->idIpSeat2, "") != 0)
            {
                uint32_t ipSeat1, ipSeat2;
                if (inet_pton(AF_INET, getConfig()->idIpSeat1, &ipSeat1) != 1 || inet_pton(AF_INET, getConfig()->idIpSeat2, &ipSeat2) != 1)
                {
                    printf("Check the IP addresses for ID games in the config file.\n");
                    exit(1);
                }
                setVariable(0x0833e473, ipSeat1);
                setVariable(0x0833e46b, ipSeat2);
            }

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0829254d, "88539e"); // RealCard --> FileCard 089e5144
                patchMemoryFromString(0x081d6c83, "eb");     // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1354;
                idTwoDigitsCardCount = false;
            }
            if (getConfig()->id5ChineseLanguage)
            {
                securityBoardSetDipSwitch(1, 1);
                securityBoardSetDipSwitch(2, 1);
            }
        }
        break;
        case INITIALD_5_JAP_SBQZ_REVA: // ID5 - DVP-0070A
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x093a92d0, 2);                      // amBackupDebugLevel
                setVariable(0x093a92e0, 2);                      // amCreditDebugLevel
                setVariable(0x093a9538, 2);                      // amDipswDebugLevel
                setVariable(0x093a953c, 2);                      // amDongleDebugLevel
                setVariable(0x093a9540, 2);                      // amEepromDebugLevel
                setVariable(0x093a9544, 2);                      // amHwmonitorDebugLevel
                setVariable(0x093a9548, 2);                      // amJvsDebugLevel
                setVariable(0x093a954c, 2);                      // amLibDebugLevel
                setVariable(0x093a9550, 2);                      // amMiscDebugLevel
                setVariable(0x093a9558, 2);                      // amSysDataDebugLevel
                setVariable(0x093a9560, 2);                      // bcLibDebugLevel
                setVariable(0x093a9554, 2);                      // amOsinfoDebugLevel
                setVariable(0x093a9564, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08745238, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x089111da, amDongleInit);
            detourFunction(0x0890fc25, amDongleIsAvailable);
            detourFunction(0x08910689, amDongleUpdate);
            detourFunction(0x089110a1, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x084e1707, 4); // Get gameID from the ELF
            amDipswContextAddr = (void *)0x093d93a8;
            detourFunction(0x0890f9b8, amDipswInit);
            detourFunction(0x0890fa3c, amDipswExit);
            detourFunction(0x0890fab1, amDipswGetData);
            detourFunction(0x0890fb28, amDipswSetLed);     // amDipswSetLed
            detourFunction(0x08321968, stubRetOne);        // isEthLinkUp
            patchMemoryFromString(0x0843f068, "c0270900"); // tickInitStoreNetwork
            // patchMemory(0x0843fed0, "e98d000000");  // tickWaitDHCP
            detourFunction(0x08307b62, stubRetOne);            // Skip Kickback initialization
            detourFunction(0x084de0dc, stubRetZero);           // doesNeedRollerCleaning
            detourFunction(0x084de0f8, stubRetZero);           // doesNeedStockerCleaning
            patchMemoryFromString(0x089e308c, "BA");           // Skips initialization
            patchMemoryFromString(0x08788e59, "e92601000090"); // Prevents Full Screen set from the game

            patchMemoryFromString(0x08441f99, "eb60"); // tickInitAddress

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a3f0, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a470, gl_Color4ub);
                detourFunction(0x0807a6b0, gl_Vertex3f);
                detourFunction(0x0807ae10, gl_TexCoord2f);
                detourFunction(0x0807aed0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x087444ff, "9090");
                cacheModedShaderFiles();

                // ATI
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807ab70, gl_ProgramStringARB);
            }

#ifdef _WIN32
            if (GPUVendor != NVIDIA_GPU && GPUVendor != AMD_GPU)
                detourFunction(0x0807b370, gl_XGetProcAddressARB);
#else
            detourFunction(0x0807b370, gl_XGetProcAddressARB);
#endif

            detourFunction(0x08388cb4, stubRetOne);  // isExistNewerSource
            patchMemoryFromString(0x0874433e, "00"); // Fix cutscenes

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0828471a, "889b9b"); // RealCard --> FileCard 089e5144
                patchMemoryFromString(0x081ce9a3, "eb");     // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1354;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_5_JAP_SBQZ_REVC: // ID5 - DVP-0070C
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x093a90f0, 2);                      // amBackupDebugLevel
                setVariable(0x093a9100, 2);                      // amCreditDebugLevel
                setVariable(0x093a9358, 2);                      // amDipswDebugLevel
                setVariable(0x093a935c, 2);                      // amDongleDebugLevel
                setVariable(0x093a9360, 2);                      // amEepromDebugLevel
                setVariable(0x093a9364, 2);                      // amHwmonitorDebugLevel
                setVariable(0x093a9368, 2);                      // amJvsDebugLevel
                setVariable(0x093a936c, 2);                      // amLibDebugLevel
                setVariable(0x093a9370, 2);                      // amMiscDebugLevel
                setVariable(0x093a9378, 2);                      // amSysDataDebugLevel
                setVariable(0x093a9380, 2);                      // bcLibDebugLevel
                setVariable(0x093a9374, 2);                      // amOsinfoDebugLevel
                setVariable(0x093a9384, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x08745c58, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x08911bfa, amDongleInit);
            detourFunction(0x08910645, amDongleIsAvailable);
            detourFunction(0x089110a9, amDongleUpdate);
            detourFunction(0x08911ac1, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x084e21e7, 4); // Get gameID from the ELF
            // patchMemoryFromString(0x084e221f, "00"); // Patch KEYCHECK
            amDipswContextAddr = (void *)0x093d91c8;

            detourFunction(0x089103d8, amDipswInit);
            detourFunction(0x0891045c, amDipswExit);
            detourFunction(0x08936289, amDipswGetData);
            detourFunction(0x089104d1, amDipswSetLed);     // amDipswSetLed
            detourFunction(0x08322268, stubRetOne);        // isEthLinkUp
            patchMemoryFromString(0x0843fac8, "C0270900"); // tickInitStoreNetwork
            // patchMemory(0x0843fed0, "e98d000000");  // tickWaitDHCP
            detourFunction(0x08308472, stubRetOne);            // Skip Kickback initialization
            detourFunction(0x084debbc, stubRetZero);           // doesNeedRollerCleaning
            detourFunction(0x084debd8, stubRetZero);           // doesNeedStockerCleaning
            patchMemoryFromString(0x089e3aac, "1af3");         // Skips initialization
            patchMemoryFromString(0x08789879, "e92601000090"); // Prevents Full Screen set from the game
            patchMemoryFromString(0x084429f9, "eb60");         // tickInitAddress

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a3f0, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a470, gl_Color4ub);
                detourFunction(0x0807a6b0, gl_Vertex3f);
                detourFunction(0x0807ae10, gl_TexCoord2f);
                detourFunction(0x0807aed0, cg_GLIsProfileSupported);
                patchMemoryFromString(0x08744f1f, "9090");
                cacheModedShaderFiles();
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807ab70, gl_ProgramStringARB);
            }

#ifdef _WIN32
            if (GPUVendor != NVIDIA_GPU && GPUVendor != AMD_GPU)
                detourFunction(0x0807b370, gl_XGetProcAddressARB);
#else
            detourFunction(0x0807b370, gl_XGetProcAddressARB);
#endif

            detourFunction(0x08389594, stubRetOne);  // isExistNewerSource
            patchMemoryFromString(0x08744d5e, "00"); // Fix cutscenes

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x0828575a, "a8a5"); // RealCard --> FileCard 089e5144
                patchMemoryFromString(0x081cf903, "eb");   // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1354;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_5_JAP_SBQZ_REVF: // ID5 - DVP-0070F
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x093e52d4, 2);                      // amBackupDebugLevel
                setVariable(0x093e52e0, 2);                      // amCreditDebugLevel
                setVariable(0x093e5538, 2);                      // amDipswDebugLevel
                setVariable(0x093e553c, 2);                      // amDongleDebugLevel
                setVariable(0x093e5540, 2);                      // amEepromDebugLevel
                setVariable(0x093e5544, 2);                      // amHwmonitorDebugLevel
                setVariable(0x093e5548, 2);                      // amJvsDebugLevel
                setVariable(0x093e554c, 2);                      // amLibDebugLevel
                setVariable(0x093e5550, 2);                      // amMiscDebugLevel
                setVariable(0x093e5558, 2);                      // amSysDataDebugLevel
                setVariable(0x093e5560, 2);                      // bcLibDebugLevel
                setVariable(0x093e5554, 2);                      // amOsinfoDebugLevel
                setVariable(0x093e5564, 0x0FFFFFFF);             // s_logMask
                detourFunction(0x0875f0a8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x08937b71, amDongleInit);
            detourFunction(0x089363fd, amDongleIsAvailable);
            detourFunction(0x08936f1e, amDongleUpdate);
            detourFunction(0x08937a37, amDongleUserInfoEx);
            memcpy(elfID, (void *)0x084fa2e2, 4);    // Get gameID from the ELF
            patchMemoryFromString(0x084fa2bc, "00"); // Patch KEYCHECK
            // Fixes
            amDipswContextAddr = (void *)0x09415388;
            detourFunction(0x08936190, amDipswInit);
            detourFunction(0x08936214, amDipswExit);
            detourFunction(0x08936289, amDipswGetData);
            detourFunction(0x089362ff, amDipswSetLed);     // amDipswSetLed
            detourFunction(0x08330368, stubRetOne);        // isEthLinkUp
            patchMemoryFromString(0x084519ee, "C0270900"); // tickInitStoreNetwork
            // patchMemory(0x08452848, "e991000000");     // tickWaitDHCP
            detourFunction(0x08316392, stubRetOne);  // Skip Kickback initialization
            detourFunction(0x084f67ce, stubRetZero); // doesNeedRollerCleaning
            detourFunction(0x084f67ea, stubRetZero); // doesNeedStockerCleaning

            patchMemoryFromString(0x08451501, "c7c300030000"); // Moves Initializing text
            patchMemoryFromString(0x0850ffd0, "00");           // Network init just once
            patchMemoryFromString(0x08a098ac, "95");           // Skips initialization
            patchMemoryFromString(0x087a2cc9, "e92601000090"); // Prevents Full Screen set from the game

            patchMemoryFromString(0x0845493b, "eb60"); // tickInitAddress
            detourFunction(0x0893dd02, stubRetZero);   // amOsinfoExecDhcpNic
            detourFunction(0x0850fba0, stubRetOne);    // isUseServerBox: online, ArcServer answers ALL.Net and INID

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0807a42c, gl_MultiTexCoord2fARB);
                detourFunction(0x0807a4ac, gl_Color4ub);
                detourFunction(0x0807a6ec, gl_Vertex3f);
                detourFunction(0x0807ae4c, gl_TexCoord2f);
                detourFunction(0x0807af0c, cg_GLIsProfileSupported);
                patchMemoryFromString(0x0875e36f, "9090");
                cacheModedShaderFiles();
                if (GPUVendor == ATI_GPU)
                    detourFunction(0x0807ab9c, gl_ProgramStringARB);
            }

#ifdef _WIN32
            if (GPUVendor != NVIDIA_GPU && GPUVendor != AMD_GPU)
                detourFunction(0x0807b3bc, gl_XGetProcAddressARB);
#else
            detourFunction(0x0807b3bc, gl_XGetProcAddressARB);
#endif

            detourFunction(0x08397aa4, stubRetOne);  // isExistNewerSource
            patchMemoryFromString(0x0875e1ae, "00"); // Fix cutscenes

            // Patch for Card Reader to use files instead
            if (getConfig()->emulateIDCardReader)
            {
                patchMemoryFromString(0x08292860, "28f29d"); // RealCard --> FileCard 089e5144
                patchMemoryFromString(0x081d7023, "eb");     // Fixes crash in findCardFiles
                patchMemoryFromString((size_t)findStaticFnAddr("_ZN11cFileCardIF9emulationEv") + 0x21, "74");
                detourFunction((size_t)findStaticFnAddr("_ZN11_sInterface10checkTrgOnENS_11PORT_NUMBEREm"), checkTrgOn);
                idCardSize = 1354;
                idTwoDigitsCardCount = false;
            }
        }
        break;
        case INITIALD_5_JAP_SBQZ_SERVERBOX:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x083b3bb8, 2);          // amBackupDebugLevel
                setVariable(0x083b3bc0, 2);          // amCreditDebugLevel
                setVariable(0x083b3e18, 2);          // amDipswDebugLevel
                setVariable(0x083b3e1c, 2);          // amDongleDebugLevel
                setVariable(0x083b3e20, 2);          // amEepromDebugLevel
                setVariable(0x083b3e24, 2);          // amHwmonitorDebugLevel
                setVariable(0x083b3e28, 2);          // amJvsDebugLevel
                setVariable(0x083b3e2c, 2);          // amLibDebugLevel
                setVariable(0x083b3e30, 2);          // amMiscDebugLevel
                setVariable(0x083b3e38, 2);          // amSysDataDebugLevel
                setVariable(0x083b3e40, 2);          // bcLibDebugLevel
                setVariable(0x083b3e34, 2);          // amOsinfoDebugLevel
                setVariable(0x083b3e44, 0x0FFFFFFF); // s_logMask
                // detourFunction(0x0852add8, _putConsoleSeparate); // Debug Messages
            }
            // Security
            detourFunction(0x080fd3ee, amDongleInit);
            detourFunction(0x080fbe39, amDongleIsAvailable);
            detourFunction(0x080fc89d, amDongleUpdate);

            detourFunction(0x080fd2b5, amDongleUserInfoEx);
            detourFunction(0x080fcda2, stubRetOne); // amDongleDecryptEx
            //   Fixes
            amDipswContextAddr = (void *)0x083bc4e8; // Address of amDipswContext
            detourFunction(0x080fbbcc, amDipswInit);
            detourFunction(0x080fbc50, amDipswExit);
            detourFunction(0x080fbcc5, amDipswGetData);
            detourFunction(0x080fbd3c, amDipswSetLed); // amDipswSetLED

            detourFunction(0x08114034, stubRetThree); // altrServer()

            // Removed because it is not implemented in windows
#ifdef __linux__
            detourFunction(0x0807f74e, getHostByName);
#endif

            patchMemoryFromString(0x0807fe5a, "e9e9000000"); // Skip network setup
                                                             // replaceCallAtAddress(0x08080222, myalAbExInit);
                                                             // patchMemory(0x08107dff, "90909090909090");
        }
        break;

        case LETS_GO_JUNGLE_SBLU:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08c083a4, 2);              // amBackupDebugLevel
                setVariable(0x08c083c0, 2);              // amCreditDebugLevel
                setVariable(0x08c08618, 2);              // amDipswDebugLevel
                setVariable(0x08c0861c, 2);              // amDongleDebugLevel
                setVariable(0x08c08620, 2);              // amEepromDebugLevel
                setVariable(0x08c08624, 2);              // amHwmonitorDebugLevel
                setVariable(0x08c08628, 2);              // amJvsDebugLevel
                setVariable(0x08c0862c, 2);              // amLibDebugLevel
                setVariable(0x08c08630, 2);              // amMiscDebugLevel
                setVariable(0x08c08638, 2);              // amSysDataDebugLevel
                setVariable(0x08c08640, 2);              // bcLibDebugLevel
                setVariable(0x08c08634, 2);              // amOsinfoDebugLevel
                setVariable(0x08c08644, 0x0FFFFFFF);     // s_logMask
                detourFunction(0x08074a8c, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x084e50d8, amDongleInit);
            detourFunction(0x084e5459, amDongleIsAvailable);
            detourFunction(0x084e537d, amDongleUpdate);
            patchMemoryFromString(0x0807b76a, "9090"); // Patch initializeArcadeBackup
            // Fixes
            amDipswContextAddr = (void *)0x08c3bba8; // Address of amDipswContext
            detourFunction(0x084e4efc, amDipswInit);
            detourFunction(0x084e4f98, amDipswExit);
            detourFunction(0x084e500e, amDipswGetData);
            detourFunction(0x084e5086, amDipswSetLed);
            patchMemoryFromString(0x0840d858, "9090"); // No full screen

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU || getConfig()->lgjRenderWithMesa)
            {
                detourFunction(0x080716e4, gl_MultiTexCoord2fARB);
                detourFunction(0x08071754, gl_Color4ub);
                detourFunction(0x08071984, gl_Vertex3f);
                detourFunction(0x08071fc4, gl_TexCoord2f);
                detourFunction(0x08072054, cg_GLIsProfileSupported);
                detourFunction(0x08071da4, gl_ProgramStringARB);
                cacheModedShaderFiles();
            }
            detourFunction(0x08072214, gl_ProgramParameters4fvNV);
            // patchMemory(0x083ef88e, "909090909090");
            detourFunction(0x08072454, gl_XGetProcAddressARB);
        }
        break;
        case LETS_GO_JUNGLE_SBLU_REVA:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08c10604, 2);              // amBackupDebugLevel
                setVariable(0x08c10620, 2);              // amCreditDebugLevel
                setVariable(0x08c10878, 2);              // amDipswDebugLevel
                setVariable(0x08c1087c, 2);              // amDongleDebugLevel
                setVariable(0x08c10880, 2);              // amEepromDebugLevel
                setVariable(0x08c10884, 2);              // amHwmonitorDebugLevel
                setVariable(0x08c10888, 2);              // amJvsDebugLevel
                setVariable(0x08c1088c, 2);              // amLibDebugLevel
                setVariable(0x08c10890, 2);              // amMiscDebugLevel
                setVariable(0x08c10898, 2);              // amSysDataDebugLevel
                setVariable(0x08c108a0, 2);              // bcLibDebugLevel
                setVariable(0x08c10894, 2);              // amOsinfoDebugLevel
                setVariable(0x08c108a4, 0x0FFFFFFF);     // s_logMask
                detourFunction(0x08074a8c, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x084e9fbc, amDongleInit);
            detourFunction(0x084ea378, amDongleIsAvailable);
            detourFunction(0x084ea29c, amDongleUpdate);
            patchMemoryFromString(0x0807b86a, "9090"); // Patch initializeArcadeBackup
            // Fixes
            amDipswContextAddr = (void *)0x08c43e08; // Address of amDipswContext
            detourFunction(0x084e9de0, amDipswInit);
            detourFunction(0x084e9e7c, amDipswExit);
            detourFunction(0x084e9ef2, amDipswGetData);
            detourFunction(0x084e9f6a, amDipswSetLed);
            patchMemoryFromString(0x084125f0, "9090"); // No full screen

            // // Mesa Patches
            if (GPUVendor != NVIDIA_GPU || getConfig()->lgjRenderWithMesa)
            {
                detourFunction(0x08071790, gl_MultiTexCoord2fARB);
                detourFunction(0x08071800, gl_Color4ub);
                detourFunction(0x08071a30, gl_Vertex3f);
                detourFunction(0x08072080, gl_TexCoord2f);
                detourFunction(0x08072110, cg_GLIsProfileSupported);
                detourFunction(0x08071e50, gl_ProgramStringARB);
                cacheModedShaderFiles();
            }
            detourFunction(0x080722e0, gl_ProgramParameters4fvNV);
            // patchMemory(0x083f4626, "909090909090");
            detourFunction(0x08072520, gl_XGetProcAddressARB);
        }
        break;
        case LETS_GO_JUNGLE_SBNR_SPECIAL:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x08c453e4, 2);              // amBackupDebugLevel
                setVariable(0x08c45400, 2);              // amCreditDebugLevel
                setVariable(0x08c45658, 2);              // amDipswDebugLevel
                setVariable(0x08c4565c, 2);              // amDongleDebugLevel
                setVariable(0x08c45660, 2);              // amEepromDebugLevel
                setVariable(0x08c45664, 2);              // amHwmonitorDebugLevel
                setVariable(0x08c45668, 2);              // amJvsDebugLevel
                setVariable(0x08c4566c, 2);              // amLibDebugLevel
                setVariable(0x08c45670, 2);              // amMiscDebugLevel
                setVariable(0x08c45678, 2);              // amSysDataDebugLevel
                setVariable(0x08c45680, 2);              // bcLibDebugLevel
                setVariable(0x08c45674, 2);              // amOsinfoDebugLevel
                setVariable(0x08c45684, 0x0FFFFFFF);     // s_logMask
                detourFunction(0x08075012, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x08510320, amDongleInit);
            detourFunction(0x085106dc, amDongleIsAvailable);
            detourFunction(0x08510600, amDongleUpdate);
            patchMemoryFromString(0x0807e609, "909090909090");
            // Fixes
            amDipswContextAddr = (void *)0x08c78be8; // Address of amDipswContext
            detourFunction(0x08510144, amDipswInit);
            detourFunction(0x085101e0, amDipswExit);
            detourFunction(0x08510256, amDipswGetData);
            detourFunction(0x085102ce, amDipswSetLed);
            patchMemoryFromString(0x08438954, "9090"); // No full screen

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU || getConfig()->lgjRenderWithMesa)
            {
                detourFunction(0x080718e0, gl_MultiTexCoord2fARB);
                detourFunction(0x08071950, gl_Color4ub);
                detourFunction(0x08071b80, gl_Vertex3f);
                detourFunction(0x08072210, gl_TexCoord2f);
                detourFunction(0x080722a0, cg_GLIsProfileSupported);
                detourFunction(0x08071fd0, gl_ProgramStringARB);
                cacheModedShaderFiles();
            }
            detourFunction(0x08072480, gl_ProgramParameters4fvNV);
            patchMemoryFromString(0x0841a98a, "909090909090");
            detourFunction(0x080726c0, gl_XGetProcAddressARB);
        }
        break;
        case MJ4_EVO_SBTA:
        {
            detourFunction(0x08840b61, amDongleInit);
            detourFunction(0x0883f3ed, amDongleIsAvailable);
            detourFunction(0x0883f40a, amDongleIsDevelop);
            detourFunction(0x0883ff0e, amDongleUpdate);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0af8ff3c; // Address of amDipswContext
            detourFunction(0x0883f180, amDipswInit);
            detourFunction(0x0883f204, amDipswExit);
            detourFunction(0x0883f279, amDipswGetData);
            detourFunction(0x0883f2ef, amDipswSetLed);

            patchMemoryFromString(0x080ea0d1, "909090909090");
            detourFunction(0x080e327c, stubRetZero); // skip checks
            detourFunction(0x080ee4fa, stubRetZero);
            patchMemoryFromString(0x080ea0bf, "75");
            patchMemoryFromString(0x08c035b8, "00");

            patchMemoryFromString(0x080eac38, "01");
            patchMemoryFromString(0x08c5fc80, "ffffffff");
            patchMemoryFromString(0x080e9322, "90909090909090909090");
            patchMemoryFromString(0x080eac82, "90909090909090909090");

            patchMemoryFromString(0x0885bc2d, "2e2f72616d2f746f2e74787400");     // Patch /home/disk2 folder
            patchMemoryFromString(0x0885bc44, "2e2f72616d2f66726f6d2e74787400"); // Patch /home/disk2 folder
            patchMemoryFromString(0x0885bc5d, "2e2f72616d2f2e746d7000");         // Patch /home/disk2 folder
            patchMemoryFromString(0x0885bcad, "2e2f72616d00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x0885bcbd, "2e2f666f6f3100");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x0885bcce, "2e2f666f6f3200");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x0885f425, "2e2f72616d2f746d7000");           // Patch /home/disk2 folder
            patchMemoryFromString(0x08862b8f, "2e2f00");                         // Patch /home/disk2 folder

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08051314, gl_ProgramStringARB);
            }
        }
        break;
        case MJ4_SBPN_REVG:
        {
            setVariable(0x0acf85d4, 2);
            setVariable(0x0acf85d0, 2);
            setVariable(0x0acf85cc, 2);
            setVariable(0x0acf85c8, 2);
            setVariable(0x0acf85c0, 2);
            setVariable(0x0acf85bc, 2);

            // Security
            detourFunction(0x08710c0a, amDongleInit);
            detourFunction(0x0870f6c5, amDongleIsAvailable);
            detourFunction(0x0870f6e2, amDongleIsDevelop);
            detourFunction(0x087100bb, amDongleUpdate);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0ad224fc; // Address of amDipswContext
            detourFunction(0x0870f458, amDipswInit);
            detourFunction(0x0870f4dc, amDipswExit);
            detourFunction(0x0870f551, amDipswGetData);
            detourFunction(0x0870f5c7, amDipswSetLed);

            detourFunction(0x080e286a, stubRetZero); // skip checks
            detourFunction(0x080ed7f8, stubRetZero);
            patchMemoryFromString(0x080e954b, "75");
            patchMemoryFromString(0x08a4cb90, "00");
            patchMemoryFromString(0x080e955d, "909090909090"); // test skip countdown

            patchMemoryFromString(0x0872bc4d, "2e2f72616d2f746f2e74787400");     // Patch /home/disk2 folder
            patchMemoryFromString(0x0872bc64, "2e2f72616d2f66726f6d2e74787400"); // Patch /home/disk2 folder
            patchMemoryFromString(0x0872bc7d, "2e2f72616d2f2e746d7000");         // Patch /home/disk2 folder
            patchMemoryFromString(0x0872bccd, "2e2f72616d00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x0872bcdd, "2e2f666f6f3100");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x0872bcee, "2e2f666f6f3200");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x0872f3de, "2e2f72616d2f746d7000");           // Patch /home/disk2 folder
            patchMemoryFromString(0x08732fd3, "2e2f00");                         // Patch /home/disk2 folder

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08050ebc, gl_ProgramStringARB);
            }
        }
        break;
        case OUTRUN_2_SP_SDX_SBMB:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug Messages
                setVariable(0x0893a2cc, 2); // amBackupDebugLevel
                setVariable(0x0893a2e0, 2); // amCreditDebugLevel
                setVariable(0x0893a538, 2); // amDipswDebugLevel
                setVariable(0x0893a53c, 2); // amDongleDebugLevel
                setVariable(0x0893a540, 2); // amEepromDebugLevel
                setVariable(0x0893a544, 2); // amHwmonitorDebugLevel
                setVariable(0x0893a548, 2); // amJvsDebugLevel
                setVariable(0x0893a54c, 2); // amLibDebugLevel
                setVariable(0x0893a550, 2); // amMiscDebugLevel
                setVariable(0x0893a554, 2); // amOsinfoDebugLevel
                setVariable(0x0893a558, 2); // amSysDataDebugLevel
                setVariable(0x0893a560, 2); // bcLibDebugLevel
            }
            // Security
            detourFunction(0x08190f0c, amDongleInit);
            detourFunction(0x0819128d, amDongleIsAvailable);
            detourFunction(0x081911b1, amDongleUpdate);
            detourFunction(0x081912ad, amDongleIsDevelop);
            // Fixes
            amDipswContextAddr = (void *)0x0896a108;
            detourFunction(0x08190d30, amDipswInit);
            detourFunction(0x08190dcc, amDipswExit);
            detourFunction(0x08190e42, amDipswGetData);
            detourFunction(0x08190eba, amDipswSetLed);

            // Makes FFB work at any camera view. An ELF that already has it (its camera check NOPed, as the
            // TeknoParrot copies) is left as it is: the byte would turn its NOPs into a call, the race start crashing
            if (*(volatile uint8_t *)0x081053a0 != 0x90)
                patchMemoryFromString(0x081053a0, "ff");

            // HMM allocator: fixes the memory allocator on modern Linux distributions
            patchMemoryFromString(0x081095ff, "9090");
            patchMemoryFromString(0x08109603, "9090");
            patchMemoryFromString(0x08109609, "77");

            // Shader Patches
            detourFunction(0x0804ca98, gl_ProgramStringARB);
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804cf38, gl_GenProgramsNV);          // Replaces glGenProgramsNV
                detourFunction(0x0804c548, gl_BindProgramNV);          // Replaces glBindProgramNV
                detourFunction(0x0804c788, gl_LoadProgramNV);          // Replaces glLoadProgramNV
                detourFunction(0x0804c4e8, gl_DeleteProgramsNV);       // Replaces glDeleteProgramsNV
                detourFunction(0x0804c938, gl_ProgramParameter4fvNV);  // Replaces glProgramParameter4fvNV
                detourFunction(0x0804ce18, gl_ProgramParameters4fvNV); // Replaces glProgramParameters4fvNV
                detourFunction(0x0804cec8, gl_ProgramParameter4fNV);   // Replaces glProgramParameter4fNV
                detourFunction(0x0804cb98, gl_IsProgramNV);            // Replaces glIsProgramNV
                detourFunction(0x0804c568, gl_EndOcclusionQueryNV);    // Replaces glEndOcclusionQueryNV
                detourFunction(0x0804d498, gl_GetOcclusionQueryuivNV); // Replaces glGetOcclusionQueryuivNV
                detourFunction(0x0804d648, gl_GenOcclusionQueriesNV);  // Replaces glGenOcclusionQueriesNV
                detourFunction(0x0804d0a8, gl_BeginOcclusionQueryNV);  // Replaces glBeginOcclusionQueryNV
            }
            detourFunction(0x0804d148, or2snprintf); // Fixes a bug in snprintf libc 2.39??
        }
        break;
        case OUTRUN_2_SP_SDX_SBMB_REVA:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug Messages
                setVariable(0x0893a24c, 2); // amBackupDebugLevel
                setVariable(0x0893a260, 2); // amCreditDebugLevel
                setVariable(0x0893a4b8, 2); // amDipswDebugLevel
                setVariable(0x0893a4bc, 2); // amDongleDebugLevel
                setVariable(0x0893a4c0, 2); // amEepromDebugLevel
                setVariable(0x0893a4c4, 2); // amHwmonitorDebugLevel
                setVariable(0x0893a4c8, 2); // amJvsDebugLevel
                setVariable(0x0893a4cc, 2); // amLibDebugLevel
                setVariable(0x0893a4d0, 2); // amMiscDebugLevel
                setVariable(0x0893a4d4, 2); // amOsinfoDebugLevel
                setVariable(0x0893a4d8, 2); // amSysDataDebugLevel
                setVariable(0x0893a4e0, 2); // bcLibDebugLevel
            }
            // Security
            detourFunction(0x08190e80, amDongleInit);
            detourFunction(0x08191201, amDongleIsAvailable);
            detourFunction(0x08191125, amDongleUpdate);
            detourFunction(0x08191221, amDongleIsDevelop);
            // Fixes
            amDipswContextAddr = (void *)0x0896A088;
            detourFunction(0x08190ca4, amDipswInit);
            detourFunction(0x08190D40, amDipswExit);
            detourFunction(0x08190db6, amDipswGetData);
            detourFunction(0x08190e2e, amDipswSetLed);

            // Makes FFB work at any camera view. An ELF that already has it (its camera check NOPed, as the
            // TeknoParrot copies) is left as it is: the byte would turn its NOPs into a call, the race start crashing
            if (*(volatile uint8_t *)0x08105334 != 0x90)
                patchMemoryFromString(0x08105334, "ff");

            // HMM allocator: fixes the memory allocator on modern Linux distributions
            patchMemoryFromString(0x08109593, "9090");
            patchMemoryFromString(0x08109597, "9090");
            patchMemoryFromString(0x0810959D, "77");

            // Shader Patches
            detourFunction(0x0804ca98, gl_ProgramStringARB);
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804cf38, gl_GenProgramsNV);          // Replaces glGenProgramsNV *
                detourFunction(0x0804c548, gl_BindProgramNV);          // Replaces glBindProgramNV *
                detourFunction(0x0804c788, gl_LoadProgramNV);          // Replaces glLoadProgramNV
                detourFunction(0x0804c4e8, gl_DeleteProgramsNV);       // Replaces glDeleteProgramsNV *
                detourFunction(0x0804c938, gl_ProgramParameter4fvNV);  // Replaces glProgramParameter4fvNV
                detourFunction(0x0804ce18, gl_ProgramParameters4fvNV); // Replaces glProgramParameters4fvNV
                detourFunction(0x0804cec8, gl_ProgramParameter4fNV);   // Replaces glProgramParameter4fNV
                detourFunction(0x0804cb98, gl_IsProgramNV);            // Replaces glIsProgramNV
                detourFunction(0x0804c568, gl_EndOcclusionQueryNV);    // Replaces glEndOcclusionQueryNV
                detourFunction(0x0804d498, gl_GetOcclusionQueryuivNV); // Replaces glGetOcclusionQueryuivNV
                detourFunction(0x0804d648, gl_GenOcclusionQueriesNV);  // Replaces glGenOcclusionQueriesNV
                detourFunction(0x0804d0a8, gl_BeginOcclusionQueryNV);  // Replaces glBeginOcclusionQueryNV
            }
            detourFunction(0x0804d148, or2snprintf); // Fixes a bug in snprintf libc 2.39??
            or2LinkAuto();                           // [Game.or2sp] LINK = AUTO
            or2SoundMixer();                         // SOUND_MUSIC, SOUND_EFFECTS, SOUND_VOICES, SOUND_CARS

            // The backup records' name: SBJJ in this ELF, SBMB in its test menu (JenTest, patched so below). The game does
            // not check it (amBackupRecordCheckValid stubbed), the test menu does: it refused the game's bookkeeping,
            // cleared it and wrote the game assignments' defaults back, the cabinet back to SDX at each visit. The game
            // assignments (EEPROM 0x1000, 0x1050) and the bookkeeping (SRAM 0x10000, 0x154d0), each with its copy
            for (size_t i = 0; i < 4; i++)
            {
                static const size_t or2RecordNames[] = {0x081b5434, 0x081b5450, 0x081b5474, 0x081b5490};
                if (memcmp((void *)or2RecordNames[i], "SBJJ", 4) == 0)
                    patchMemoryFromString(or2RecordNames[i] + 2, "4d42"); // SBMB
            }

            // Only apply these patches if skipOutrunCabinetCheck is enabled, for a cabinet without a drive board. The
            // emulated board passes the checks: skipping the steering wheel's as well leaves the wheel without force
            // feedback
            if (config->skipOutrunCabinetCheck && getConfig()->emulateDriveboard)
                log_warn("SKIP_OUTRUN_CABINET_CHECK ignored: the emulated drive board passes the cabinet checks, and "
                         "skipping them leaves the wheel without force feedback");
            else if (config->skipOutrunCabinetCheck)
            {
                // Bypass checks for Actuator and Force Feedback
                detourFunction(0x08103eaa, stubRetOne); // Steering wheel
                detourFunction(0x08105d88, stubRetOne); // Actuator
            }

            // The physics force feedback works without the drive board: its start-up (about 12 s of black screen,
            // System_Ctrl's step 8) shortened and the tower's skipped. Read at the start only.
            // - With the emulated drive board, CabinetCtrl_InitDriver still runs to its end (state 0xC at 0x0866d460),
            //   so that the game sends its drive board frames: the original force feedback when FFB_PHYSICS is
            //   switched off in game, and the game's own effects. Only its two waits are cut to a frame: 90 frames
            //   (state 1) and the 600 frames of the wheel's centring (state 5, which never reaches the centre with the
            //   emulated board and ends at that time-out). The start-up then takes about 10 frames.
            // - Without it there is no original force feedback to keep, the start-up is left out.
            if (config->ffbPhysics)
            {
                if (getConfig()->emulateDriveboard)
                {
                    patchMemoryFromString(0x08103f7d, "01000000"); // state 1's wait: 0x5a frames
                    patchMemoryFromString(0x081041d2, "01000000"); // the centring's time-out: 0x258 frames
                }
                else
                    detourFunction(0x08103eaa, stubRetOne); // CabinetCtrl_InitDriver
                detourFunction(0x08105d88, stubRetOne);     // hardacuIsInitEnd
            }

            // Always enable FFB commands output
            if (getConfig()->emulateDriveboard)
            {
                patchMemoryFromString(0x081e2180, "df43"); // driveboard patches
                patchMemoryFromString(0x0810401b, "0c");
                detourFunction(0x08105d88, stubRetOne); // actuator stub
            }
        }
        break;
        case OUTRUN_2_SP_SDX_SBMB_REVA_TEST:
        case OUTRUN_2_SP_SDX_SBMB_REVA_TEST2:
        {
            // Security
            detourFunction(0x08066220, amDongleInit);
            detourFunction(0x080665a1, amDongleIsAvailable);
            detourFunction(0x080664c5, amDongleUpdate);
            detourFunction(0x080665c1, amDongleIsDevelop);

            // Fixes
            amDipswContextAddr = (void *)0x080980e8; // Address of amDipswContext
            detourFunction(0x08066044, amDipswInit);
            detourFunction(0x080660e0, amDipswExit);
            detourFunction(0x08066156, amDipswGetData);
            detourFunction(0x080661ce, amDipswSetLed); // Stub amDipswSetLed

            // Patch to allow selection of all cabinet types
            patchMemoryFromString(0x08054ac4, "9090909090");

            if (gId == OUTRUN_2_SP_SDX_SBMB_REVA_TEST2)
            {
                patchMemoryFromString(0x8049D03, "2003");
                patchMemoryFromString(0x8049DFB, "2003");
                patchMemoryFromString(0x8049E21, "2003");
                patchMemoryFromString(0x8049E84, "2003");
                patchMemoryFromString(0x804A43D, "2003");
                patchMemoryFromString(0x804A490, "2003");
                patchMemoryFromString(0x8054948, "893424");
                patchMemoryFromString(0x8055018, "2003");
                patchMemoryFromString(0x80554BF, "2003");
                patchMemoryFromString(0x805559A, "2003");
                patchMemoryFromString(0x8064831, "5589e583ec28");
                patchMemoryFromString(0x806BC94, "2003");
                patchMemoryFromString(0x806BCDA, "2003");
                patchMemoryFromString(0x8071D16, "4d42");
                patchMemoryFromString(0x8071D32, "4d42");
                patchMemoryFromString(0x8071D56, "4d42");
                patchMemoryFromString(0x8071D72, "4d42");
                patchMemoryFromString(0x8072435, "4d42");
                patchMemoryFromString(0x8072E87, "7953");
                patchMemoryFromString(0x8072E92, "7953");
                patchMemoryFromString(0x807D331, "2003");
                patchMemoryFromString(0x807D4A6, "2003");
                patchMemoryFromString(0x807DC49, "2003");
                patchMemoryFromString(0x807F758, "2003");
            }
        }
        break;
        case OUTRUN_2_SP_SDX_SBMB_TEST:
        {
            // Security
            detourFunction(0x08066204, amDongleInit);
            detourFunction(0x08066585, amDongleIsAvailable);
            detourFunction(0x080664a9, amDongleUpdate);
            detourFunction(0x080665a5, amDongleIsDevelop);

            // Fixes
            amDipswContextAddr = (void *)0x080980e8; // Address of amDipswContext
            detourFunction(0x08066028, amDipswInit);
            detourFunction(0x080660c4, amDipswExit);
            detourFunction(0x0806613a, amDipswGetData);
            detourFunction(0x080661b2, amDipswSetLed); // Stub amDipswSetLed
            detourFunction(0x08066028, amDipswInit);

            // Patch to allow selection of all cabinet types
            patchMemoryFromString(0x08054a88, "9090909090");
        }
        break;
        case PRIMEVAL_HUNT_SBPP:
        {
            // Security
            detourFunction(0x08141770, amDongleInit);
            detourFunction(0x08140229, amDongleIsAvailable);
            detourFunction(0x08140c1f, amDongleUpdate);
            patchMemoryFromString(0x08055264, "EB");
            // Fixes
            amDipswContextAddr = (void *)0x0a96d488; // Address of amDipswContext
            detourFunction(0x0813ffbc, amDipswInit);
            detourFunction(0x08140040, amDipswExit);
            detourFunction(0x081400b5, amDipswGetData);
            detourFunction(0x0814012c, stubRetZero);
            patchMemoryFromString(0x08052cb2, "9090909090");
            cacheModedShaderFiles();

            // Texture glitch hooks
            replaceCallAtAddress(0x0805ad98, phBindFeedbackTexture);
            replaceCallAtAddress(0x0805aeaa, phBindFeedbackTexture);
            replaceCallAtAddress(0x0805c93b, phBindFeedbackTexture);
        }
        break;
        case QUIZ_AXA_SBMS:
        {
            detourFunction(0x084247d8, amDongleInit);
            detourFunction(0x08423291, amDongleIsAvailable);
            detourFunction(0x084232ae, amDongleIsDevelop);
            detourFunction(0x08423c87, amDongleUpdate);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x149041c8; // Address of amDipswContext
            detourFunction(0x08423024, amDipswInit);
            detourFunction(0x084230a8, amDipswExit);
            detourFunction(0x0842311d, amDipswGetData);
            detourFunction(0x08423194, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804f196, "9090909090"); //__intel_new_proc_init_P

            // patchMemoryFromString(0x084d012c, "f270");
            patchMemoryFromString(0x08297154, "9609");
            detourFunction(0x082B2866, stubRetZero);
            detourFunction(0x08484e4a, stubRetZero); // error log
            detourFunction(0x0831f450, stubRetZero);

            // patchMemoryFromString(0x08326098, "9090909090");

            cacheModedShaderFiles();
            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheNnstdshader();
                patchMemoryFromString(0x082c8ec3, "01");
                replaceCallAtAddress(0x0838bc3d, compileWithCGC);
                replaceCallAtAddress(0x0838bce1, compileWithCGC);
            }
        }
        break;
        case QUIZ_AXA_SBUR_LIVE:
        {
            detourFunction(0x0888a7b2, amDongleInit);
            detourFunction(0x0888926d, amDongleIsAvailable);
            detourFunction(0x0888928a, amDongleIsDevelop);
            detourFunction(0x08889c63, amDongleUpdate);

            // Fixes and patches
            amDipswContextAddr = (void *)0x149041c8; // Address of amDipswContext
            detourFunction(0x08889000, amDipswInit);
            detourFunction(0x08889084, amDipswExit);
            detourFunction(0x088890f9, amDipswGetData);
            detourFunction(0x0888916f, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804f461, "9090909090"); //__intel_new_proc_init_P

            patchMemoryFromString(0x089735a0, "cfbf");
            patchMemoryFromString(0x086cf979, "75");
            detourFunction(0x0866fb64, stubRetZero);
            detourFunction(0x088dafe6, stubRetZero); // error log

            cacheModedShaderFiles();
            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheNnstdshader();
                patchMemoryFromString(0x0869b80f, "01");
                replaceCallAtAddress(0x087c2a0f, compileWithCGC);
                replaceCallAtAddress(0x087c2ab1, compileWithCGC);
            }
        }
        break;
        case RAMBO_SBQL:
        {
            // Security
            detourFunction(0x082c4746, amDongleInit);
            detourFunction(0x082c3201, amDongleIsAvailable);
            detourFunction(0x082c3bf7, amDongleUpdate);
            detourFunction(0x082c460d, amDongleUserInfoEx);
            detourFunction(0x082c321e, amDongleIsDevelop);
            detourFunction(0x080e4262, stubRetZero);
            detourFunction(0x080e3e94, stubRetZero);
            // patchMemoryFromString(0x080e3f1d, "EB");
            // patchMemoryFromString(0x080e3f79, "01");
            patchMemoryFromString(0x080e3e2e, "EB");
            // Fixes
            amDipswContextAddr = (void *)0x082c2f94;
            detourFunction(0x082c2f94, amDipswInit);
            detourFunction(0x082c3018, amDipswExit);
            detourFunction(0x082c308d, amDipswGetData);
            detourFunction(0x082c3103, amDipswSetLed);
            detourFunction(0x080c7192, stubRetZero); // AppGarbageCollectionOnce, silence log spam
            // Reload button (emulated JVS only, a passthrough board has no such switch)
            if (getConfig()->emulateJVS)
            {
                ramboGunMgrAddr = 0x0842fe74;
                detourFunction(0x08067bd6, ramboGetReloadOn);
            }

            securityBoardSetDipSwitch(1, getConfig()->ramboGunsSwitch);

            cacheModedShaderFiles();
            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheNnstdshader();
                patchMemoryFromString(0x080b3d71, "01"); // Compile using CGC
                replaceCallAtAddress(0x082015bf, compileWithCGC);
                replaceCallAtAddress(0x082012c1, compileWithCGC);
            }
        }
        break;
        case RAMBO_SBSS_CHINA:
        {
            // Security
            detourFunction(0x082c463a, amDongleInit);
            detourFunction(0x082c30f5, amDongleIsAvailable);
            detourFunction(0x082c3aeb, amDongleUpdate);
            detourFunction(0x082c4501, amDongleUserInfoEx);
            detourFunction(0x082c3112, amDongleIsDevelop);
            detourFunction(0x080e40f6, stubRetZero);
            detourFunction(0x080e3d28, stubRetZero);
            // patchMemoryFromString(0x080e3f1d, "EB");
            // patchMemoryFromString(0x080e3f79, "01");
            patchMemoryFromString(0x080e3cc2, "EB");
            // Fixes
            amDipswContextAddr = (void *)0x0acadfc8;
            detourFunction(0x082c2e88, amDipswInit);
            detourFunction(0x082c2f0c, amDipswExit);
            detourFunction(0x082c2f81, amDipswGetData);
            detourFunction(0x082c2ff7, amDipswSetLed);
            detourFunction(0x080c70d6, stubRetZero); // AppGarbageCollectionOnce, silence log spam
            // Reload button (emulated JVS only, a passthrough board has no such switch)
            if (getConfig()->emulateJVS)
            {
                ramboGunMgrAddr = 0x084304d4;
                detourFunction(0x08067b3e, ramboGetReloadOn);
            }

            securityBoardSetDipSwitch(1, getConfig()->ramboGunsSwitch);

            cacheModedShaderFiles();
            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheNnstdshader();
                patchMemoryFromString(0x080b3cb5, "01"); // Compile using CGC
                replaceCallAtAddress(0x082014b3, compileWithCGC);
                replaceCallAtAddress(0x082011b5, compileWithCGC);
            }
        }
        break;
        case DEAD_HEAT_US:
        {
            // As dh_emu.c: the dongle, the link group, and two objects the game tears down badly when it quits
            detourFunction(0x084B9FD0, dhHaspLogin);
            detourFunction(0x084BADC8, dhHaspRead);
            detourFunction(0x084BA248, dhHaspDecrypt);
            detourFunction(0x08458500, dhLinkGroupId);
            namcoLinkAuto(0x08452820, 0x084528D0, 0x08452910); // [Game.deadheat] LINK = AUTO
            patchMemoryFromString(0x0845D9D0, "c3"); // the network object's teardown
            patchMemoryFromString(0x08465C70, "c3"); // the audio object's teardown
            deadHeatIoInstall();                     // the cabinet's I/O and wheel boards
        }
        break;
        case DEAD_HEAT_RIDERS:
        {
            // Its USB key is answered by the libusb bridge (sysBridge.cpp); its N2 I/O and Kickback boards as Dead
            // Heat's
            deadHeatIoInstall();
        }
        break;
        case NIRIN:
        {
            // Its HASP key answered as Dead Heat's (clHASP::check: login, a read, its decryption only shown as the
            // serial number)
            detourFunction(0x083455C0, dhHaspLogin);
            detourFunction(0x083463B8, dhHaspRead);
            detourFunction(0x08345838, dhHaspDecrypt);
            replaceCallAtAddress(0x0808A016, nirinHandleRead); // clHandleSetting::init's read
            // Its cabinet's postmount script makes the two save folders beside a.elf (the game makes what is inside)
            sharedMkdir("save0", 0755);
            sharedMkdir("save1", 0755);
            deadHeatIoInstall(); // the N2 I/O board, as Dead Heat's
            detourFunction(0x08084B80, nirinGetIPString); // the cabinets' addresses for its link
            // Its test menu's return to the factory settings (clTestModeManager::initialize) sets OPERATION TYPE MULTI
            // (IS_BATTLE, +0x10), an error alone: SINGLE, as its first settings (linkSettings.c), unless LINK_ID is set
            if (getConfig()->linkId <= 0)
                patchMemoryFromString(0x083250CA, "00");
            nirinBattleUpdateOriginal = trampolineHook((void *)0x080DD510, nirinBattleUpdate, 0); // its battle's traces
        }
        break;
        case WANGAN_MIDNIGHT_MT3:
        case WANGAN_MIDNIGHT_MT3DX:
        {
            // NVIDIA's arcade driver is built into the program: its display calls and OpenGL entry points go to the
            // loader's window and OpenGL
            admBridgeInstall();
            namcoHaspInstall();  // its HASP key, from a memory image beside the game
            n2SoundInstall();    // NVIDIA's OpenAL in the program: OpenAL Soft's
            deadHeatIoInstall(); // the N2 I/O board as Nirin's, the Kickback wheel board as Dead Heat's
            n2CardPrinterInstall(); // the card reader-printer on its serial port, its cards in files
            mt3RivalFeatureFix();   // the real-time movie's rival without a character: no garbage start position
            mt3LogBufInstall();     // its traces in the log
            mt3HaspTraceInstall();  // its key's state and the link's key errors, as warnings
            // [Game.mt3] NO_CARD_READER: played as with the test menu's CARD R/W OFF (clTestMode::isNoUseCardDevice);
            // isEnableCardDevice gives 0 then, as it does with CARD R/W OFF (3DX+ asks it for its card screens)
            void *noCardDevice = findStaticFnAddr("_ZNK10clTestMode17isNoUseCardDeviceEv");
            void *enableCardDevice = findStaticFnAddr("_ZNK10clTestMode18isEnableCardDeviceEv");
            if (getConfig()->noCardReader && noCardDevice)
                detourFunction((size_t)noCardDevice, stubRetOne);
            if (getConfig()->noCardReader && enableCardDevice)
                detourFunction((size_t)enableCardDevice, stubRetZero);
            // [Game.mt3] LINK = AUTO: the cabinets found on the network (lanLink.c), the first started is 1; PCB ID
            // (0 for cabinet 1) and TOTAL MACHINE taken from them whatever the test menu says
            void *pcbId = findStaticFnAddr("_ZNK10clTestMode8getPcbIdEv");
            void *totalMachine = findStaticFnAddr("_ZNK10clTestMode15getTotalMachineEv");
            if (getConfig()->lanLink == 1 && pcbId && totalMachine && lanLinkStart(4))
            {
                detourFunction((size_t)pcbId, mt3LinkPcbId);
                detourFunction((size_t)totalMachine, mt3LinkTotalMachine);
            }
            else if (getConfig()->lanLink == 1)
                log_warn("Link: LINK = AUTO not applied (clTestMode not found or no network): the test menu decides");
            // Maximum Tune 3DX+: its data/config.lua says JAMMA = FALSE (the keyboard instead of the N2 board): the
            // board's branch taken whatever it says, in clMain::init and both clMain::clMain
            if (gId == WANGAN_MIDNIGHT_MT3DX)
            {
                patchMemoryFromString(0x088C55C1, "9090");
                patchMemoryFromString(0x088C6456, "9090");
                patchMemoryFromString(0x088CAC06, "9090");
                // The test permission the boot sequence gives (clMain +0x19, set by seqBoot) is gone by the demo
                // in this version, where Maximum Tune 3 keeps it: the demo (seqAtructMovie) takes Test without it
                patchMemoryFromString(0x087974AC, "9090");
            }
        }
        break;
        case RING_RIDERS:
        case TOKYO_COP:
        case GAELCO_TUNING_RACE:
        {
            gaelcoIoInstall(); // their interface board, reached through Gaelco's system calls
            gaelcoLinkAuto();  // [Game.tokyocop] / [Game.gaelcotuning] LINK = AUTO
            // Tokyo Cop's motion platform is not there: ProcesaPlataforma waits for it to reach its place and, after
            // 1800 frames, shows "MOTION SYSTEM ERROR!" for good. Always its state of the test menu's MOTION SYSTEM OFF
            if (gId == TOKYO_COP)
                patchMemoryFromString(0x080C027E, "9090");
        }
        break;
        case CRUISN_BLAST:
        {
            cruisnBlastInstall(); // its dongle, its cabinet's paths (hardware/rawthrills)
        }
        break;
        case MAXIMUM_HEAT_3D:
        {
            // Dead Heat's engine (US DRIVE rev. 8807): the same patches, at its addresses
            detourFunction(0x08592BF0, dhHaspLogin);
            detourFunction(0x085939E8, dhHaspRead);
            detourFunction(0x08592E68, dhHaspDecrypt);
            detourFunction(0x08530EF0, dhLinkGroupId);
            namcoLinkAuto(0x0852B0D0, 0x0852B180, 0x0852B1C0); // [Game.maxheat3d] LINK = AUTO
            patchMemoryFromString(0x08536480, "c3"); // the network object's teardown
            patchMemoryFromString(0x0853E830, "c3"); // the audio object's teardown
            deadHeatIoInstall();
            if (!getConfig()->stereo3d)
                maximumHeat3dFlat();
        }
        break;
        case R_TUNED_SBQW:
        {
            // Security
            detourFunction(0x08366846, amDongleInit);
            detourFunction(0x08365301, amDongleIsAvailable);
            detourFunction(0x08365cf7, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x08578be8;
            detourFunction(0x08365094, amDipswInit);
            detourFunction(0x08365118, amDipswExit);
            detourFunction(0x08365203, amDipswSetLed);
            detourFunction(0x0836518d, amDipswGetData);
            patchMemoryFromString(0x8388C90, "2e2f72616d2f746f2e74787400");     // Patch /home/disk2 folder
            patchMemoryFromString(0x8388CA7, "2e2f72616d2f66726f6d2e74787400"); // Patch /home/disk2 folder
            patchMemoryFromString(0x8388CC0, "2e2f72616d2f2e746d7000");         // Patch /home/disk2 folder
            patchMemoryFromString(0x8388D10, "2e2f72616d00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x8388D20, "2e2f666f6f3100");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x8388D31, "2e2f666f6f3200");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x83C979E, "2e2f00");                         // Patch /home/disk2 folder
            patchMemoryFromString(0x838C498, "2e2f524f4d5f4c414e472f656e00");   // Patch /home/disk0 folder

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x080507e8, gl_ProgramStringARB);
            }
            // Disable Force Feedback check?
            // patchMemoryFromString(0x0817f8d9, "891c2490909090");
            // patchMemoryFromString(0x0817f8e5, "ebc5");

            // Network
            if (rtunedLinkAuto()) // [Game.r-tuned] LINK = AUTO: the SRAM's link settings and addresses the link's
            {
                if (rtunedGetCabs() > 1)
                    detourFunction(0x08051088, rtunedBind);
                break;
            }
            rtunedGetLinkIdandCabs();
            if (rtunedGetCabs() == 1)
                break;
            rtunedSetIPs();
            detourFunction(0x08051088, rtunedBind);
        }
        break;
        case SEGABOOT_2_4_SYM:
        {
            if (config->showDebugMessages == 1)
            {
                setVariable(0x0808da48, 2);          // amAdtecDebugLevel
                setVariable(0x0808cf8c, 2);          // amAtaDebugLevel
                setVariable(0x0808cf90, 2);          // amBackupDebugLevel
                setVariable(0x0808cf94, 2);          // amChunkDataDebugLevel
                setVariable(0x0808cfa0, 2);          // amCreditDebugLevel
                setVariable(0x0808d1f8, 2);          // amDipswDebugLevel
                setVariable(0x0808d1fc, 2);          // amDiskDebugLevel
                setVariable(0x0808d200, 2);          // amDongleDebugLevel
                setVariable(0x0808d204, 2);          // amEepromDebugLevel
                setVariable(0x0808d208, 2);          // amHmDebugLevel
                setVariable(0x0808d210, 2);          // amJvsDebugLevel
                setVariable(0x0808d214, 2);          // amLibDebugLevel
                setVariable(0x0808d218, 2);          // amMiscDebugLevel
                setVariable(0x0808d21c, 2);          // amSysDataDebugLevel
                setVariable(0x0808d220, 2);          // bcLibDebugLevel
                setVariable(0x0808cf58, 2);          // g_DebugLevel
                setVariable(0x0808d224, 0x0FFFFFFF); // logmask
            }

            detourFunction(0x0805e8b0, amDongleInit);
            detourFunction(0x0805ebc3, amDongleIsAvailable);
            detourFunction(0x0805eb2a, amDongleUpdate);
            detourFunction(0x0805c30b, amDipswGetData);
            amDipswContextAddr = (void *)0x0809c12c;
            detourFunction(0x0805c200, amDipswInit);
            detourFunction(0x0805c383, amDipswSetLed);
            detourFunction(0x0805ebe3, stubRetOne); // amDongleIsDevelop
        }
        break;
        case SEGABOOT_2_4:
        {
            // amDongle and amDipsw drive the SMBus/GPIO with raw in/out port instructions, which
            // fault on Windows. The remaining dongle I/O (SMBus send/recv, amDongleExit) only runs
            // when amDongleInit has set its context flag at 0x080b9b80, so detouring it covers them.
            detourFunction(0x08088054, amDongleInit);
            detourFunction(0x08088410, amDongleIsAvailable);
            amDipswContextAddr = (void *)0x080b974c; // amDipswInit's "initialized" flag
            detourFunction(0x0808576c, amDipswInit);
            detourFunction(0x08085808, amDipswExit);
            detourFunction(0x0808587e, amDipswGetData);
            detourFunction(0x080858f6, amDipswSetLed);
            
            detourFunction(0x08088430, stubRetOne); //amDongleIsDevelop
            setVariable(0x080a022c, (size_t)"3.00"); // CPU MODEL names {UNKNOWN, PENTIUM 4, CELERON}, replace UNKNOWN
        }
        break;
        case SEGA_RACE_TV_SBPF:
        {
            // Security
            detourFunction(0x084d5b40, amDongleInit);
            detourFunction(0x084d45f9, amDongleIsAvailable);
            detourFunction(0x084d4fef, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x08df9cec;
            detourFunction(0x084d438c, amDipswInit);
            detourFunction(0x084d4410, amDipswExit);
            detourFunction(0x084d44fc, amDipswSetLed);
            detourFunction(0x084d4485, amDipswGetData);
            patchMemoryFromString(0x0804edb2, "9090909090"); //__intel_new_proc_init_P
            detourFunction(0x08178e6c, stubRetOne);          // _ZN7am_ctrl18SetNetworkAddrEth0Ejj.
            srtvLinkAuto();                                  // [Game.srtv] LINK = AUTO
            srtvFfbInstall();                                // the car read for FFB_PHYSICS

            detourFunction(0x0804e594, gl_XGetProcAddressARB);
            srtvElfShaderPatcher();

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                patchMemoryFromString(0x082d3ce9, "9090"); // Force GL_NVX_conditional_render
            }
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SBLC_REVA:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug Messages
                setVariable(0x0a737c60, 2);          // amBackupDebugLevel
                setVariable(0x0a737c64, 2);          // amChunkDataDebugLevel
                setVariable(0x0a737c80, 2);          // amCreditDebugLevel
                setVariable(0x0a737ed8, 2);          // amDipswDebugLevel
                setVariable(0x0a737edc, 2);          // amDiskDebugLevel
                setVariable(0x0a737ee0, 2);          // amDongleDebugLevel
                setVariable(0x0a737ee4, 2);          // amEepromDebugLevel
                setVariable(0x0a737ee8, 2);          // amHmDebugLevel
                setVariable(0x0a737ef0, 2);          // amJvsDebugLevel
                setVariable(0x0a737f14, 2);          // amLibDebugLevel
                setVariable(0x0a737f18, 2);          // amMiscDebugLevel
                setVariable(0x0a737f1c, 2);          // amSysDataDebugLevel
                setVariable(0x0a737f20, 2);          // bcLibDebugLevel
                setVariable(0x0a737f24, 0x0FFFFFFF); // s_logMask
            }
            // Security
            detourFunction(0x08320178, amDongleInit);
            detourFunction(0x08320459, amDongleIsAvailable);
            detourFunction(0x083203c0, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x0a7686cc; // Address of amDipswContext
            detourFunction(0x0831dccc, amDipswInit);
            detourFunction(0x0831dd61, amDipswExit);
            detourFunction(0x0831ddd7, amDipswGetData);
            detourFunction(0x0831de4f, amDipswSetLed);

            // Patch comparison check
            patchMemoryFromString(0x081b502a, "c7420400000001");

            // Patch fullscreen
            detourFunction(0x08376405, stubRetZero);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804d034, "9090909090"); //__intel_new_proc_init_P

            // Shader Fixes
            cacheModedShaderFiles();

            detourFunction(0x0804c8b4, gl_XGetProcAddressARB); // glXGetProcAddressARB

            //  test GLX
            //  detourFunction(0x0804c8b4, gl_XGetProcAddressARB); // glXGetProcAddressARB
            //  detourFunction(0x0804ce44, glXToSDLSwapBuffers);   // glXSwapBuffers
            //  detourFunction(0x0828ac7c, glxSDLmyCreateWindow);  // CreateWindow

            // detourFunction(0x08195fd8, stubReturn); // CMouseMgr::Update
            // patchMemory(0x0828a92a, "9090909090");  // IzPadServerExecute
            // patchMemory(0x0828a936, "9090909090");  // IzMouseServerExecute
            // patchMemory(0x0828a942, "9090909090");  // IzKeybdServerExecute

            if (!getConfig()->hideCursor)
            {
                CPlayer_MainOri = (void (*)(int))trampolineHook((void *)0x08161c98, CPlayer_Main, 6);
                detourFunction(0x0804be14, hod4VsPrintf);
            }

            patchHod4CpuFrequency(0x0828e9e4); // IzTimerInitialize
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SBLC_REVA_TEST:
        {
            detourFunction(0x080677a0, amDongleInit);
            detourFunction(0x08067a81, amDongleIsAvailable);
            detourFunction(0x080679e8, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x080a7a48; // Address of amDipswContext
            detourFunction(0x08067548, amDipswInit);
            detourFunction(0x080675dd, amDipswExit);
            detourFunction(0x08067653, amDipswGetData);
            detourFunction(0x080676cb, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804e46c, "9090909090"); //__intel_new_proc_init_P

            // Enables gun vibration
            securityBoardSetDipSwitch(1, 1);
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SBLC_REVB:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug Messages
                setVariable(0x0a715c40, 2);          // amBackupDebugLevel
                setVariable(0x0a715c44, 2);          // amChunkDataDebugLevel
                setVariable(0x0a715c60, 2);          // amCreditDebugLevel
                setVariable(0x0a715eb8, 2);          // amDipswDebugLevel
                setVariable(0x0a715ebc, 2);          // amDiskDebugLevel
                setVariable(0x0a715ec0, 2);          // amDongleDebugLevel
                setVariable(0x0a715ec4, 2);          // amEepromDebugLevel
                setVariable(0x0a715ec8, 2);          // amHmDebugLevel
                setVariable(0x0a715ed0, 2);          // amJvsDebugLevel
                setVariable(0x0a715ed4, 2);          // amLibDebugLevel
                setVariable(0x0a715ed8, 2);          // amMiscDebugLevel
                setVariable(0x0a715edc, 2);          // amSysDataDebugLevel
                setVariable(0x0a715ee0, 2);          // bcLibDebugLevel
                setVariable(0x0a715ee4, 0x0FFFFFFF); // s_logMask
            }
            // Security
            detourFunction(0x0831ad24, amDongleInit);
            detourFunction(0x0831b037, amDongleIsAvailable);
            detourFunction(0x0831af9e, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x0a74688c; // Address of amDipswContext
            detourFunction(0x08318674, amDipswInit);
            detourFunction(0x08318709, amDipswExit);
            detourFunction(0x0831877f, amDipswGetData);
            detourFunction(0x083187f7, amDipswSetLed);

            // Patch comparison check
            patchMemoryFromString(0x081b58be, "c7420400000001");

            // Patch fullscreen
            detourFunction(0x083723a9, stubRetZero);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804d054, "9090909090"); //__intel_new_proc_init_P

            // Shader Fixes
            cacheModedShaderFiles();

            detourFunction(0x0804c8e4, gl_XGetProcAddressARB); // glXGetProcAddressARB

            // test GLX
            // detourFunction(0x0804c8e4, gl_XGetProcAddressARB); // glXGetProcAddressARB
            // detourFunction(0x0804ce64, glXToSDLSwapBuffers);   // glXSwapBuffers
            // detourFunction(0x08285604, glxSDLmyCreateWindow);

            // detourFunction(0x081968b8, stubReturn); // CMouseMgr::Update
            // patchMemory(0x082852b2, "9090909090");  // IzPadServerExecute
            // patchMemory(0x082852be, "9090909090");  // IzMouseServerExecute
            // patchMemory(0x082852ca, "9090909090");  // IzKeybdServerExecute

            if (!getConfig()->hideCursor)
            {
                CPlayer_MainOri = (void (*)(int))trampolineHook((void *)0x08162494, CPlayer_Main, 6);
                detourFunction(0x0804be04, hod4VsPrintf);
            }

            patchHod4CpuFrequency(0x08289324); // IzTimerInitialize
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SBLC_REVB_TEST:
        {
            detourFunction(0x0806228c, amDongleInit);
            detourFunction(0x0806259f, amDongleIsAvailable);
            detourFunction(0x08062506, amDongleUpdate);
            // //  Fixes
            amDipswContextAddr = (void *)0x080980e8; // Address of amDipswContext
            detourFunction(0x08062034, amDipswInit);
            detourFunction(0x080620c9, amDipswExit);
            detourFunction(0x0806213f, amDipswGetData);
            detourFunction(0x080621b7, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x08049f4d, "9090909090"); //__intel_new_proc_init_P

            // Enables gun vibration
            securityBoardSetDipSwitch(1, 1);
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SBLC_REVC:
        {
            // Security
            detourFunction(0x0831ad04, amDongleInit);
            detourFunction(0x0831b017, amDongleIsAvailable);
            detourFunction(0x0831af7e, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x0a74688c; // Address of amDipswContext
            detourFunction(0x08318654, amDipswInit);
            detourFunction(0x083186e9, amDipswExit);
            detourFunction(0x0831875f, amDipswGetData);
            detourFunction(0x083187d7, amDipswSetLed);

            // Patch comparison check
            patchMemoryFromString(0x081b58be, "c7420400000001");

            // Patch fullscreen
            detourFunction(0x08372391, stubRetZero);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804d054, "9090909090"); //__intel_new_proc_init_P

            // Shader Fixes
            cacheModedShaderFiles();

            detourFunction(0x0804c8e4, gl_XGetProcAddressARB); // glXGetProcAddressARB

            // test GLX
            // detourFunction(0x0804c8e4, gl_XGetProcAddressARB); // glXGetProcAddressARB
            // detourFunction(0x0804ce64, glXToSDLSwapBuffers);   // glXSwapBuffers
            // detourFunction(0x08285604, glxSDLmyCreateWindow);

            // detourFunction(0x081968b8, stubReturn); // CMouseMgr::Update
            // patchMemory(0x082852b2, "9090909090");  // IzPadServerExecute
            // patchMemory(0x082852be, "9090909090");  // IzMouseServerExecute
            // patchMemory(0x082852ca, "9090909090");  // IzKeybdServerExecute

            if (!getConfig()->hideCursor)
            {
                CPlayer_MainOri = (void (*)(int))trampolineHook((void *)0x08162494, CPlayer_Main, 6);
                detourFunction(0x0804be04, hod4VsPrintf);
            }

            patchHod4CpuFrequency(0x08289324); // IzTimerInitialize
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SBLC_REVC_TEST:
        {
            detourFunction(0x0806226c, amDongleInit);
            detourFunction(0x0806257f, amDongleIsAvailable);
            detourFunction(0x080624e6, amDongleUpdate);
            //  Fixes
            amDipswContextAddr = (void *)0x080980c8; // Address of amDipswContext
            detourFunction(0x08062014, amDipswInit);
            detourFunction(0x080620a9, amDipswExit);
            detourFunction(0x0806211f, amDipswGetData);
            detourFunction(0x08062197, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x08049f4d, "9090909090"); //__intel_new_proc_init_P

            // Enables gun vibration
            securityBoardSetDipSwitch(1, 1);
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS:
        {
            detourFunction(0x082faafc, amDongleInit);
            detourFunction(0x082fae0f, amDongleIsAvailable);
            detourFunction(0x082fad76, amDongleUpdate);
            patchMemoryFromString(0x08194db9, "9090");
            patchMemoryFromString(0x08194dc1, "01");
            // Fixes
            amDipswContextAddr = (void *)0x0a6c32ec; // Address of amDipswContext
            detourFunction(0x082f844c, amDipswInit);
            detourFunction(0x082f84e1, amDipswExit);
            detourFunction(0x082f8557, amDipswGetData);
            detourFunction(0x082f85cf, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804d1d4, "9090909090"); //__intel_new_proc_init_P

            // CRI's VSYNC thread runs the vsync servers twice per tick, so a Sofdec movie with no
            // audio track (title.sfd) gets its clock advanced 2 frames per frame and skips every
            // other one. Drop the second call.
            patchMemoryFromString(0x08338c8f, "9090909090");

            // Shader Fixes
            cacheModedShaderFiles();
            patchHod4CpuFrequency(0x0826826c); // IzTimerInitialize
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_REVB:
        {
            detourFunction(0x08363438, amDongleInit);
            detourFunction(0x0836374b, amDongleIsAvailable);
            detourFunction(0x083636b2, amDongleUpdate);
            patchMemoryFromString(0x081f9491, "9090");
            patchMemoryFromString(0x081f9499, "01");
            // Fixes
            amDipswContextAddr = (void *)0x0a6f3f0c; // Address of amDipswContext
            detourFunction(0x08360d88, amDipswInit);
            detourFunction(0x08360e1d, amDipswExit);
            detourFunction(0x08360e93, amDipswGetData);
            detourFunction(0x08360f0b, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804d6c4, "9090909090"); //__intel_new_proc_init_P

            detourFunction(0x0804cf10, gl_XGetProcAddressARB); // glXGetProcAddressARB

            // CRI's VSYNC thread runs the vsync servers twice per tick, so a Sofdec movie with no
            // audio track (title.sfd) gets its clock advanced 2 frames per frame and skips every
            // other one. Drop the second call.
            patchMemoryFromString(0x083a61e7, "9090909090");

            // Shader Fixes
            cacheModedShaderFiles();
            patchHod4CpuFrequency(0x082d016e); // IzTimerInitialize
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_REVB_TEST:
        {
            detourFunction(0x0806e914, amDongleInit);
            detourFunction(0x0806ec27, amDongleIsAvailable);
            detourFunction(0x0806eb8e, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x080adfe8; // Address of amDipswContext
            detourFunction(0x0806e6bc, amDipswInit);
            detourFunction(0x0806e751, amDipswExit);
            detourFunction(0x0806e7c7, amDipswGetData);
            detourFunction(0x0806e83f, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x08054820, "9090909090"); //__intel_new_proc_init_P
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_TEST:
        {
            detourFunction(0x0806e9ec, amDongleInit);
            detourFunction(0x0806ecff, amDongleIsAvailable);
            detourFunction(0x0806ec66, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x080b2e88; // Address of amDipswContext
            detourFunction(0x0806e794, amDipswInit);
            detourFunction(0x0806e829, amDipswExit);
            detourFunction(0x0806e89f, amDipswGetData);
            detourFunction(0x0806e917, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x08054bf0, "9090909090"); //__intel_new_proc_init_P
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_EX_SBRC:
        {
            detourFunction(0x084ba886, amDongleInit);
            detourFunction(0x084b9341, amDongleIsAvailable);
            detourFunction(0x084b9d37, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x0aa79c0c;
            detourFunction(0x084b6970, amDipswInit);
            detourFunction(0x084b69f4, amDipswExit);
            detourFunction(0x084b6a69, amDipswGetData);
            detourFunction(0x084b6adf, amDipswSetLed);
            detourFunction(0x084ba23b, stubRetOne); // amDongleDecryptEx
            patchMemoryFromString(0x081896c2, "01");

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804e4a7, "9090909090"); //__intel_new_proc_init_P

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheModedShaderFiles();
                cacheNnstdshader();
                replaceCallAtAddress(0x08370aa7, compileWithCGC);
                replaceCallAtAddress(0x08370bb6, compileWithCGC);
            }

#ifdef _WIN32
            replaceCallAtAddress(0x0844176a, stubRetOne);
            replaceCallAtAddress(0x084417cd, stubRetOne);
#endif

            // test GLX
            // detourFunction(0x0804dcc4, gl_XGetProcAddressARB); // glXGetProcAddressARB
            // detourFunction(0x0804e304, glXToSDLSwapBuffers);   // glXSwapBuffers
            // detourFunction(0x0835220a, glxSDLmyCreateWindow);  // CreateWindow
        }
        break;
        case THE_HOUSE_OF_THE_DEAD_EX_SBRC_TEST:
        {
            detourFunction(0x08078996, amDongleInit);
            detourFunction(0x08077451, amDongleIsAvailable);
            detourFunction(0x08077e47, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x080c5f88; // Address of amDipswContext
            detourFunction(0x080771e4, amDipswInit);
            detourFunction(0x08077268, amDipswExit);
            detourFunction(0x080772dd, amDipswGetData);
            detourFunction(0x08077353, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x0804a042, "9090909090"); //__intel_new_proc_init_P
        }
        break;
        case TOO_SPICY_SBMV:
        {
            // Security
            detourFunction(0x0831cf02, amDongleInit);
            detourFunction(0x0831b94d, amDongleIsAvailable);
            detourFunction(0x0831c3b1, amDongleUpdate);
            patchMemoryFromString(0x081f7f8f, "9090");
            patchMemoryFromString(0x081f7fa7, "9090909090909090");
            patchMemoryFromString(0x081f7fb0, "01");
            patchMemoryFromString(0x081f7fb4, "909090");
            patchMemoryFromString(0x08210f27, "9090");
            patchMemoryFromString(0x08210f3c, "9090909090909090");
            patchMemoryFromString(0x08210f45, "01");
            patchMemoryFromString(0x08210f49, "909090");
            patchMemoryFromString(0x082ef5d0, "9090909090");
            // Fixes
            amDipswContextAddr = (void *)0x0c8ed0cc;
            detourFunction(0x08318f84, amDipswInit);
            detourFunction(0x08319008, amDipswExit);
            detourFunction(0x0831907d, amDipswGetData);
            detourFunction(0x083190f4, amDipswSetLed);
            detourFunction(0x081f7dba, stubRetOne); // CheckApplicationValid

            // CPU patch to support AMD processors
            patchMemoryFromString(0x08202a51, "9090909090"); //__intel_new_proc_init_P

            // unlock characters
            detourFunction(0x081cbcd2, stubRetOne);

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                loadLibCg();
                cacheModedShaderFiles();
                cacheNnstdshader();
                patchMemoryFromString(0x081ef9d8, "01"); // Force the game to recompile the shaders using cgc
                replaceCallAtAddress(0x08259fe5, compileWithCGC);
                replaceCallAtAddress(0x0825a089, compileWithCGC);
            }
        }
        break;
        case TOO_SPICY_SBMV_TEST:
        {
            // Security
            detourFunction(0x0806a286, amDongleInit);
            detourFunction(0x08068cd1, amDongleIsAvailable);
            detourFunction(0x08069735, amDongleUpdate);
            patchMemoryFromString(0x08056989, "9090");
            patchMemoryFromString(0x080569a7, "01");
            patchMemoryFromString(0x080569ab, "909090");
            // Fixes
            amDipswContextAddr = (void *)0x080a9988; // Address of amDipswContext
            detourFunction(0x08068a64, amDipswInit);
            detourFunction(0x08068ae8, amDipswExit);
            detourFunction(0x08068b5d, amDipswGetData);
            detourFunction(0x08068bd4, amDipswSetLed);

            // CPU patch to support AMD processors
            patchMemoryFromString(0x080564c8, "9090909090"); //__intel_new_proc_init_P
        }
        break;
        case VIRTUA_FIGHTER_5_SBLM:
        {
            // Security
            detourFunction(0x084580e8, amDongleInit);
            detourFunction(0x08458362, amDongleUpdate);
            detourFunction(0x08458436, amDongleIsAvailable);
            detourFunction(0x08458456, amDongleIsDevelop);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0b3fcd08; // Address of amDipswContext
            detourFunction(0x08457f0c, amDipswInit);
            detourFunction(0x08457fa8, amDipswExit);
            detourFunction(0x0845801e, amDipswGetData);
            detourFunction(0x08458096, amDipswSetLed);
            detourFunction(0x08085dea, stubRetZero); // Stub returns 0
            detourFunction(0x08097624, stubRetZero); // Stub returns 0
            detourFunction(0x082f3892, stubRetZero); // Stub returns 0
            detourFunction(0x082f5dac, stubRetZero); // Stub returns 0
            patchMemoryFromString(0x080a378f, "b800000000");

            patchMemoryFromString(0x847ED73, "2e2f72616d2f746573743100"); // Patch /home/disk2 folder
            patchMemoryFromString(0x847ED89, "2e2f72616d2f746573743200"); // Patch /home/disk2 folder
            patchMemoryFromString(0x847EE44, "2e2f72616d00");             // Patch /home/disk2 folder
            patchMemoryFromString(0x847EE54, "2e2f72616d2f746d7000");     // Patch /home/disk2 folder
            patchMemoryFromString(0x85180C9, "2e2f00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x847C2B0, "2e2f00");                   // Patch /home/disk1 folder

            detourFunction(0x080862d0, stubRetZero);
            patchMemoryFromString(0x080a368b, "02");
            patchMemoryFromString(0x080a36de, "9090909090");
            patchMemoryFromString(0x080a35ed, "ffffffff");
            patchMemoryFromString(0x080a3620, "ffffffff");
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08051b9c, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBLM_EXPORT:
        {
            // Security
            detourFunction(0x084fca4c, amDongleInit);
            detourFunction(0x084fcd2c, amDongleUpdate);
            detourFunction(0x084fce08, amDongleIsAvailable);
            detourFunction(0x084fce28, amDongleIsDevelop);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0bd8df28; // Address of amDipswContext
            detourFunction(0x084fc870, amDipswInit);
            detourFunction(0x084fc90c, amDipswExit);
            detourFunction(0x084fc982, amDipswGetData);
            detourFunction(0x084fc9fa, amDipswSetLed);
            detourFunction(0x08094d28, stubRetZero);
            patchMemoryFromString(0x080a29a5, "EB");

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0805160c, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBUV_REVA:
        {
            // Security
            detourFunction(0x0888f4ba, amDongleInit);
            detourFunction(0x0888df75, amDongleIsAvailable);
            detourFunction(0x0888e96b, amDongleUpdate);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x093a4848; // Address of amDipswContext
            detourFunction(0x0888dd08, amDipswInit);
            detourFunction(0x0888dd8c, amDipswExit);
            detourFunction(0x0888de01, amDipswGetData);
            detourFunction(0x0888de77, amDipswSetLed); // Stub amDipswSetLed

            patchMemoryFromString(0x080e2bad, "EB");
            patchMemoryFromString(0x081082cd, "EB");
            patchMemoryFromString(0x08122598, "05");
            detourFunction(0x08122c56, stubReturn);
            patchMemoryFromString(0x88AB02A, "2e2f72616d2f746f2e74787400");     // Patch /home/disk2 folder
            patchMemoryFromString(0x88AB041, "2e2f72616d2f66726f6d2e74787400"); // Patch /home/disk2 folder
            patchMemoryFromString(0x88AB05A, "2e2f72616d2f2e746d7000");         // Patch /home/disk2 folder
            patchMemoryFromString(0x88AB08D, "2e2f72616d00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x88AB0C1, "2e2f666f6f3100");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x88AB0D2, "2e2f666f6f3200");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x89C8F24, "2e2f00");                         // Patch /home/disk2 folder
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052aa4, gl_ProgramStringARB);
            }
            if (GPUVendor != NVIDIA_GPU || GPUVendor == ATI_GPU)
            {
                hookVf5FSExposure(0x08148279, 0x0814844a, 0x08148b42, 0x08148d52);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBXX_REVB:
        {
            // Security
            detourFunction(0x088af07d, amDongleInit);
            detourFunction(0x088ad909, amDongleIsAvailable);
            detourFunction(0x088ae42a, amDongleUpdate);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x091c6f28; // Address of amDipswContext
            detourFunction(0x088ad69c, amDipswInit);
            detourFunction(0x088ad720, amDipswExit);
            detourFunction(0x088ad795, amDipswGetData);
            detourFunction(0x088ad80b, amDipswSetLed); // Stub amDipswSetLed

#ifdef __linux__
            if (getConfig()->enableNetworkPatches)
            {
                // Skip dhcpd-bin check
                detourFunction(0x088b4f0e, stubRetZero);

                // Patch the broadcast address
                vf5SetBroadcastAddrOri = (void (*)(int, int, char *))trampolineHook((void *)0x08122a2c, setVf5BroadcastAddr, 7);
            }
            else
            {
#endif
                patchMemoryFromString(0x080e4c9b, "EB");
                patchMemoryFromString(0x08108444, "EB");
                patchMemoryFromString(0x081229c0, "05");
                detourFunction(0x08123240, stubReturn);
#ifdef __linux__
            }
#endif

            // Patch to accept other res as server
            patchMemoryFromString(0x08108455, "eb");

            patchMemoryFromString(0x88CAC4A, "2e2f72616d2f746f2e74787400");     // Patch /home/disk2 folder
            patchMemoryFromString(0x88CAC61, "2e2f72616d2f66726f6d2e74787400"); // Patch /home/disk2 folder
            patchMemoryFromString(0x88CAC7A, "2e2f72616d2f2e746d7000");         // Patch /home/disk2 folder
            patchMemoryFromString(0x88CACAD, "2e2f72616d00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x88CACBD, "2e2f666f6f3100");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x88CACCE, "2e2f666f6f3200");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x89DE5AA, "2e2f00");                         // Patch /home/disk2 folder

            patchMemoryFromString(0x88cacad, "2e2f72616d00");
            patchMemoryFromString(0x89ec9a4, "2e2f00");
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052840, gl_ProgramStringARB);
            }
            if (GPUVendor != NVIDIA_GPU || GPUVendor == ATI_GPU)
            {
                hookVf5FSExposure(0x08148a47, 0x08148c18, 0x08149310, 0x08149520);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBXX_REVB_6000:
        {
            // Security
            detourFunction(0x088b1866, amDongleInit);
            detourFunction(0x088b0321, amDongleIsAvailable);
            detourFunction(0x088b0d17, amDongleUpdate);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x093ce7c8; // Address of amDipswContext
            detourFunction(0x088b00b4, amDipswInit);
            detourFunction(0x088b0138, amDipswExit);
            detourFunction(0x088b01ad, amDipswGetData);
            detourFunction(0x088b0223, amDipswSetLed); // Stub amDipswSetLed

#if __linux__
            if (getConfig()->enableNetworkPatches)
            {
                // Skip dhcpd-bin check
                detourFunction(0x088b76e6, stubRetZero);

                // Patch the broadcast address
                vf5SetBroadcastAddrOri = (void (*)(int, int, char *))trampolineHook((void *)0x08122a60, setVf5BroadcastAddr, 7);
            }
            else
            {

#endif
                patchMemoryFromString(0x080e4ff5, "EB");
                patchMemoryFromString(0x081084d5, "EB");
                patchMemoryFromString(0x081229f4, "05");
                detourFunction(0x0812326e, stubReturn);
#if __linux__
            }
#endif

            // Patch Resolution
            patchMemoryFromString(0x081084d5, "EB");
            patchMemoryFromString(0x88CD42A, "2e2f72616d2f746f2e74787400");     // Patch /home/disk2 folder
            patchMemoryFromString(0x88CD441, "2e2f72616d2f66726f6d2e74787400"); // Patch /home/disk2 folder
            patchMemoryFromString(0x88CD45A, "2e2f72616d2f2e746d7000");         // Patch /home/disk2 folder
            patchMemoryFromString(0x88CD48D, "2e2f72616d00");                   // Patch /home/disk2 folder
            patchMemoryFromString(0x88CD49D, "2e2f666f6f3100");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x88CD4AE, "2e2f666f6f3200");                 // Patch /home/disk2 folder
            patchMemoryFromString(0x89ED9C4, "2e2f00");                         // Patch /home/disk2 folder

            patchMemoryFromString(0x88cd48d, "2e2f72616d00");
            patchMemoryFromString(0x89ed9c4, "2e2f00");

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052b20, gl_ProgramStringARB);
            }
            if (GPUVendor != NVIDIA_GPU || GPUVendor == ATI_GPU)
            {
                hookVf5FSExposure(0x081489f7, 0x08148bc8, 0x081492c0, 0x081494d0);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBQU_R:
        {
            // Security
            detourFunction(0x08740e1a, amDongleInit);
            detourFunction(0x0873f8d5, amDongleIsAvailable);
            detourFunction(0x0873f8f2, amDongleIsDevelop);
            detourFunction(0x087402cb, amDongleUpdate);
            // detourFunction(0x08740ce1, amDongleUserInfoEx);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x09109ac8; // Address of amDipswContext
            detourFunction(0x0873f668, amDipswInit);
            detourFunction(0x0873f6ec, amDipswExit);
            detourFunction(0x0873f761, amDipswGetData);
            detourFunction(0x0873f7d7, amDipswSetLed);
            detourFunction(0x080c6f88, stubRetZero);
            detourFunction(0x080e6924, stubRetZero);
            detourFunction(0x084d4190, stubRetZero);
            detourFunction(0x084d5604, stubRetZero);
            patchMemoryFromString(0x080ff2c7, "b800000000");

            detourFunction(0x080c6700, stubRetZero);
            patchMemoryFromString(0x080fef09, "02");
            patchMemoryFromString(0x080fef53, "909090909090");
            patchMemoryFromString(0x0810030c, "ffffffff");
            patchMemoryFromString(0x08100313, "ffffffff");

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052a68, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBQU_R_REVD:
        {
            // Security
            detourFunction(0x0880024e, amDongleInit);
            detourFunction(0x087fed09, amDongleIsAvailable);
            detourFunction(0x087fed26, amDongleIsDevelop);
            detourFunction(0x087ff6ff, amDongleUpdate);
            // detourFunction(0x08740ce1, amDongleUserInfoEx);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x092870a8; // Address of amDipswContext
            detourFunction(0x087fea9c, amDipswInit);
            detourFunction(0x087feb20, amDipswExit);
            detourFunction(0x087feb95, amDipswGetData);
            detourFunction(0x087fec0b, amDipswSetLed);
            detourFunction(0x080dc6ee, stubRetZero);
            detourFunction(0x080feee8, stubRetZero);
            detourFunction(0x0853f942, stubRetZero);
            detourFunction(0x08540996, stubRetZero);
            patchMemoryFromString(0x081181d8, "b800000000");

            detourFunction(0x080dbdc4, stubRetZero);
            patchMemoryFromString(0x08117e56, "02");
            patchMemoryFromString(0x08117ea0, "909090909090");
            patchMemoryFromString(0x08119204, "ffffffff");
            patchMemoryFromString(0x0811920b, "ffffffff");

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052a84, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBQU_R_REVG:
        {
            // Security
            detourFunction(0x0885ab46, amDongleInit);
            detourFunction(0x08859601, amDongleIsAvailable);
            detourFunction(0x0885961e, amDongleIsDevelop);
            detourFunction(0x08859ff7, amDongleUpdate);
            // detourFunction(0x08740ce1, amDongleUserInfoEx);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x09351b08; // Address of amDipswContext
            detourFunction(0x08859394, amDipswInit);
            detourFunction(0x08859418, amDipswExit);
            detourFunction(0x0885948d, amDipswGetData);
            detourFunction(0x08859503, amDipswSetLed);
            detourFunction(0x080dc9d6, stubRetZero);
            detourFunction(0x080fe46c, stubRetZero);
            detourFunction(0x0856a01c, stubRetZero);
            detourFunction(0x0856aab0, stubRetZero);
            patchMemoryFromString(0x08118358, "b800000000");

            detourFunction(0x080dc0ac, stubRetZero);
            patchMemoryFromString(0x08117fd6, "02");
            patchMemoryFromString(0x08118020, "909090909090");
            patchMemoryFromString(0x08119384, "ffffffff");
            patchMemoryFromString(0x0811938b, "ffffffff");

            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052a70, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBQU_REVA:
        {
            // Security
            detourFunction(0x084620a8, amDongleInit);
            detourFunction(0x0846234d, amDongleUpdate);
            detourFunction(0x08462429, amDongleIsAvailable);
            detourFunction(0x08462449, amDongleIsDevelop);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0b40b1a8; // Address of amDipswContext
            detourFunction(0x08461ecc, amDipswInit);
            detourFunction(0x08461f68, amDipswExit);
            detourFunction(0x08461fde, amDipswGetData);
            detourFunction(0x08462056, amDipswSetLed);
            detourFunction(0x080884e2, stubRetZero); // Stub returns 0
            detourFunction(0x0809a1a0, stubRetZero); // Stub returns 0
            detourFunction(0x082fa9fc, stubRetZero); // Stub returns 0
            detourFunction(0x082fce2c, stubRetZero); // Stub returns 0
            patchMemoryFromString(0x080a6407, "b800000000");

            // patchMemory(0x, "2e2f72616d2f746573743100"); // Patch /home/disk2 folder
            // patchMemory(0x, "2e2f72616d2f746573743200"); // Patch /home/disk2 folder
            patchMemoryFromString(0x08489b3b, "2e2f72616d00");         // Patch /home/disk2 folder
            patchMemoryFromString(0x08489bf4, "2e2f72616d2f746d7000"); // Patch /home/disk2 folder
            patchMemoryFromString(0x0852328a, "2e2f00");               // Patch /home/disk2 folder
            patchMemoryFromString(0x084870d9, "2e2f00");               // Patch /home/disk1 folder

            detourFunction(0x080889c8, stubRetZero);
            patchMemoryFromString(0x080a6303, "02");
            patchMemoryFromString(0x080a6356, "9090909090");
            patchMemoryFromString(0x080a6265, "ffffffff");
            patchMemoryFromString(0x080a6298, "ffffffff");
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08051c4c, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBQU_REVB:
        {
            // Security
            detourFunction(0x0850fd5c, amDongleInit);
            detourFunction(0x08510001, amDongleUpdate);
            detourFunction(0x085100dd, amDongleIsAvailable);
            detourFunction(0x085100fd, amDongleIsDevelop);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0bd36c68; // Address of amDipswContext
            detourFunction(0x0850fb80, amDipswInit);
            detourFunction(0x0850fc1c, amDipswExit);
            detourFunction(0x0850fc92, amDipswGetData);
            detourFunction(0x0850fd0a, amDipswSetLed);
            detourFunction(0x080936d8, stubRetZero); // Stub returns 0
            detourFunction(0x080a800c, stubRetZero); // Stub returns 0
            detourFunction(0x08376746, stubRetZero); // Stub returns 0
            detourFunction(0x08378a38, stubRetZero); // Stub returns 0
            patchMemoryFromString(0x080b5733, "b800000000");

            patchMemoryFromString(0x08533c38, "2e2f72616d00");         // Patch /home/disk2 folder
            patchMemoryFromString(0x08538741, "2e2f72616d2f746d7000"); // Patch /home/disk2 folder
            patchMemoryFromString(0x085e5993, "2e2f00");               // Patch /home/disk2 folder
            patchMemoryFromString(0x08535239, "2e2f00");               // Patch /home/disk1 folder

            detourFunction(0x08093be0, stubRetZero);
            patchMemoryFromString(0x080B562F, "02");
            patchMemoryFromString(0x080b5682, "9090909090");
            patchMemoryFromString(0x080B5591, "ffffffff");
            patchMemoryFromString(0x080B55C4, "ffffffff");
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052088, gl_ProgramStringARB);
            }
        }
        break;
        case VIRTUA_FIGHTER_5_SBQU_REVE: // Also the public REV C version
        {
            // Security
            detourFunction(0x085c6010, amDongleInit);
            detourFunction(0x085c62f0, amDongleUpdate);
            detourFunction(0x085c63cc, amDongleIsAvailable);
            detourFunction(0x085c63ec, amDongleIsDevelop);

            // Fixes and patches to bypss network check
            amDipswContextAddr = (void *)0x0d4d2b08; // Address of amDipswContext
            detourFunction(0x085c5e34, amDipswInit);
            detourFunction(0x085c5ed0, amDipswExit);
            detourFunction(0x085c5f46, amDipswGetData);
            detourFunction(0x085c5fbe, amDipswSetLed); // Stub amDipswSetLed
            detourFunction(0x080b3426, stubRetZero);   // Stub returns 0
            detourFunction(0x080cb6d4, stubRetZero);   // Stub returns 0
            detourFunction(0x0840889e, stubRetZero);   // Stub returns 0
            detourFunction(0x0840ab90, stubRetZero);   // Stub returns 0
            patchMemoryFromString(0x080e1743, "EB");
            patchMemoryFromString(0x080e17af, "b800000000"); // Patch IDK what

            patchMemoryFromString(0x085eb718, "2e2f72616d00");         // Patch /home/disk2 folder
            patchMemoryFromString(0x085f1b41, "2e2f72616d2f746d7000"); // Patch /home/disk2 folder
            patchMemoryFromString(0x086a196b, "2e2f00");               // Patch /home/disk2 folder
            patchMemoryFromString(0x085ee110, "2e2f00");               // Patch /home/disk1 folder

            detourFunction(0x080b3938, stubRetZero); // ok
            patchMemoryFromString(0x080e1663, "02");
            patchMemoryFromString(0x080e16b6, "9090909090");
            patchMemoryFromString(0x080e15bd, "ffffffff");
            patchMemoryFromString(0x080e15f7, "ffffffff");
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x08052fbc, gl_ProgramStringARB);
            }
            //
            patchMemoryFromString(0x080e173c, "B810000000");
        }
        break;
        case VIRTUA_TENNIS_3_SBKX:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x080a0240, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0831c07c, amDongleInit);
            detourFunction(0x0831c38f, amDongleIsAvailable);
            detourFunction(0x0831c2f6, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x08907388;
            detourFunction(0x0831be24, amDipswInit);
            detourFunction(0x0831beb9, amDipswExit);
            detourFunction(0x0831bf2f, amDipswGetData);
            detourFunction(0x0831bfa7, stubRetZero);
            setVariable(0x0827a7c7, 0x34891beb); // Disable Fullscreen set from the game

            detourFunction(0x08177acc, stubRetOne); // Patch seterror

            // Mesa
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804d458, cg_GLGetLatestProfile);
                detourFunction(0x0804dcd8, cg_GLIsProfileSupported);
                detourFunction(0x0804d468, gl_Color4ub);
                detourFunction(0x0804d628, gl_Vertex3f);
                detourFunction(0x0804dc58, gl_TexCoord2f);
                patchMemoryFromString(0x082744f6, "31FF90");
                cacheModedShaderFiles();
                // Had to intercept some CPP file methods.
                replaceCallAtAddress(0x0819ca67, vt3Open);
                replaceCallAtAddress(0x0819caa6, vt3Tellg);
                replaceCallAtAddress(0x0819caf4, vt3Read);
                replaceCallAtAddress(0x0819cb3a, vt3Close);
            }
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_TEST:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x08054c64, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0815f060, amDongleInit);
            detourFunction(0x0815f373, amDongleIsAvailable);
            detourFunction(0x0815f2da, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x085e4a6c; // Address of amDipswContext
            detourFunction(0x0815c9b0, amDipswInit);
            detourFunction(0x0815ca45, amDipswExit);
            detourFunction(0x0815cabb, amDipswGetData);
            detourFunction(0x0815cb33, amDipswSetLed);
            patchMemoryFromString(0x0806f983, "EB"); // Avoid Full Screen set from Game

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804ce54, cg_GLIsProfileSupported);
                detourFunction(0x0804c724, gl_Color4ub);
                detourFunction(0x0804c8b4, gl_Vertex3f);
                detourFunction(0x0804cdc4, gl_TexCoord2f);
                patchMemoryFromString(0x0806a01a, "31FF90");
                cacheModedShaderFiles();
            }
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_REVA:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x080a026c, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0831c120, amDongleInit);
            detourFunction(0x0831c433, amDongleIsAvailable);
            detourFunction(0x0831c39a, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x08908308;
            detourFunction(0x0831bec8, amDipswInit);
            detourFunction(0x0831bf5d, amDipswExit);
            detourFunction(0x0831bfd3, amDipswGetData);
            detourFunction(0x0831c04b, stubRetZero);
            setVariable(0x0827a7f7, 0x34891beb);    // Disable Fullscreen set from the game
            detourFunction(0x08177afc, stubRetOne); // Patch seterror

            // Mesa
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804d458, cg_GLGetLatestProfile);
                detourFunction(0x0804dcd8, cg_GLIsProfileSupported);
                detourFunction(0x0804d468, gl_Color4ub);
                detourFunction(0x0804d628, gl_Vertex3f);
                detourFunction(0x0804dc58, gl_TexCoord2f);
                patchMemoryFromString(0x08274526, "31FF90");
                cacheModedShaderFiles();
                // Had to intercept some CPP file methods.
                replaceCallAtAddress(0x0819ca97, vt3Open);
                replaceCallAtAddress(0x0819cad6, vt3Tellg);
                replaceCallAtAddress(0x0819cb24, vt3Read);
                replaceCallAtAddress(0x0819cb6a, vt3Close);
            }
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_REVA_TEST:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x08054c64, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0815f580, amDongleInit);
            detourFunction(0x0815f893, amDongleIsAvailable);
            detourFunction(0x0815f7fa, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x085e492c; // Address of amDipswContext
            detourFunction(0x0815ced0, amDipswInit);
            detourFunction(0x0815cf65, amDipswExit);
            detourFunction(0x0815cfdb, amDipswGetData);
            detourFunction(0x0815d053, amDipswSetLed);
            patchMemoryFromString(0x0806fd8f, "EB"); // Avoid Full Screen set from Game

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804ce54, cg_GLIsProfileSupported);
                detourFunction(0x0804c724, gl_Color4ub);
                detourFunction(0x0804c8b4, gl_Vertex3f);
                detourFunction(0x0804cdc4, gl_TexCoord2f);
                patchMemoryFromString(0x0806a01a, "31FF90");
                cacheModedShaderFiles();
            }
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_REVB:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x080a0336, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0831c30c, amDongleInit);
            detourFunction(0x0831c61f, amDongleIsAvailable);
            detourFunction(0x0831c586, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x089085a8;
            detourFunction(0x0831c0b4, amDipswInit);
            detourFunction(0x0831c149, amDipswExit);
            detourFunction(0x0831c1bf, amDipswGetData);
            detourFunction(0x0831c237, stubRetZero);
            setVariable(0x0827a9e3, 0x34891beb);    // Disable Fullscreen set from the game
            detourFunction(0x08177bf0, stubRetOne); // Patch seterror

            // Mesa
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804d458, cg_GLGetLatestProfile);
                detourFunction(0x0804dcd8, cg_GLIsProfileSupported);
                detourFunction(0x0804d468, gl_Color4ub);
                detourFunction(0x0804d628, gl_Vertex3f);
                detourFunction(0x0804dc58, gl_TexCoord2f);
                patchMemoryFromString(0x08274712, "31FF90");
                cacheModedShaderFiles();
                // Had to intercept some CPP file methods.
                replaceCallAtAddress(0x0819cc83, vt3Open);
                replaceCallAtAddress(0x0819ccc2, vt3Tellg);
                replaceCallAtAddress(0x0819cd10, vt3Read);
                replaceCallAtAddress(0x0819cd56, vt3Close);
            }
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_REVB_TEST:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x08054d14, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0815f224, amDongleInit);
            detourFunction(0x0815f537, amDongleIsAvailable);
            detourFunction(0x0815f49e, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x085e46cc; // Address of amDipswContext
            detourFunction(0x0815cb74, amDipswInit);
            detourFunction(0x0815cc09, amDipswExit);
            detourFunction(0x0815cc7f, amDipswGetData);
            detourFunction(0x0815ccf7, amDipswSetLed);
            patchMemoryFromString(0x0806fa33, "EB"); // Avoid Full Screen set from Game

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804ce54, cg_GLIsProfileSupported);
                detourFunction(0x0804c724, gl_Color4ub);
                detourFunction(0x0804c8b4, gl_Vertex3f);
                detourFunction(0x0804cdc4, gl_TexCoord2f);
                patchMemoryFromString(0x0806a0ca, "31FF90");
                cacheModedShaderFiles();
            }
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_REVC:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x080a0362, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0831c724, amDongleInit);
            detourFunction(0x0831ca37, amDongleIsAvailable);
            detourFunction(0x0831c99e, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x08902908;
            detourFunction(0x0831c4cc, amDipswInit);
            detourFunction(0x0831c561, amDipswExit);
            detourFunction(0x0831c5d7, amDipswGetData);
            detourFunction(0x0831c64f, stubRetZero);
            setVariable(0x0827ae1b, 0x34891beb);    // Disable Fullscreen set from the game
            detourFunction(0x08177c1c, stubRetOne); // Patch seterror

            // Mesa
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804d458, cg_GLGetLatestProfile);
                detourFunction(0x0804dcd8, cg_GLIsProfileSupported);
                detourFunction(0x0804d468, gl_Color4ub);
                detourFunction(0x0804d628, gl_Vertex3f);
                detourFunction(0x0804dc58, gl_TexCoord2f);
                patchMemoryFromString(0x0827473e, "31FF90");

                cacheModedShaderFiles();
                // Had to intercept some CPP file methods.
                replaceCallAtAddress(0x0819ccaf, vt3Open);
                replaceCallAtAddress(0x0819ccee, vt3Tellg);
                replaceCallAtAddress(0x0819cd3c, vt3Read);
                replaceCallAtAddress(0x0819cd82, vt3Close);
            }
            // test GLX
            // patchMemory(0x0827173b, "909090909090");
            // detourFunction(0x0804e048, gl_XGetProcAddressARB); // glXGetProcAddressARB
            // detourFunction(0x0804e608, glXToSDLSwapBuffers);   // glXSwapBuffers
            // detourFunction(0x0827ae42, glxSDLmyCreateWindow);
        }
        break;
        case VIRTUA_TENNIS_3_SBKX_REVC_TEST:
        {
            if (config->showDebugMessages == 1)
            {
                // Debug
                detourFunction(0x08054d14, _putConsole); // Debug Messages
            }
            // Security
            detourFunction(0x0815f610, amDongleInit);
            detourFunction(0x0815f923, amDongleIsAvailable);
            detourFunction(0x0815f88a, amDongleUpdate);
            // Fixes
            amDipswContextAddr = (void *)0x085e492c; // Address of amDipswContext
            detourFunction(0x0815cf60, amDipswInit);
            detourFunction(0x0815cff5, amDipswExit);
            detourFunction(0x0815d06b, amDipswGetData);
            detourFunction(0x0815d0e3, amDipswSetLed);
            patchMemoryFromString(0x0806fe3f, "EB"); // Avoid Full Screen set from Game

            // Mesa Patches
            if (GPUVendor != NVIDIA_GPU)
            {
                detourFunction(0x0804ce54, cg_GLIsProfileSupported);
                detourFunction(0x0804c724, gl_Color4ub);
                detourFunction(0x0804c8b4, gl_Vertex3f);
                detourFunction(0x0804cdc4, gl_TexCoord2f);
                patchMemoryFromString(0x0806a0ca, "31FF90");
                cacheModedShaderFiles();
            }
        }
        break;
        default:
            break;
    }
    // Initial D 4 and 5 with a wheel (not the server boxes): their feedback board's frames to the FFB model
    if (config->gameGroup == GROUP_ID4_EXP || config->gameGroup == GROUP_ID4_JAP || config->gameGroup == GROUP_ID5)
        idFeedbackInstall();
    return 0;
}
