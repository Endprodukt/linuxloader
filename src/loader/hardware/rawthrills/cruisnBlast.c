// Raw Thrills' Cruis'n Blast (2017, g5 engine), version 1.25: the cabinet's program as the HASP envelope decrypted it in
// memory, dumped (`game`, file CRC 0xb919dbd6). Ported from the Linux support of aderumier's linuxloader fork
// (https://github.com/aderumier/linuxloader, branch rawthrills, by SPiRiT, CC BY-NC-SA 4.0: src/loader/rawthrills), its
// addresses and its way of answering the game; written again for this loader's Windows ELF loader.
//
// - The dongle (Aladdin HASP HL): its API answered in the game (hasp_login and the others), the dongle's memory a
//   128-byte image with the cabinet type, a flag and a serial number, kept in dongle_memory.dmp once the game writes
//   it (its factory setup flag). The data comes decrypted with the dump: DongleEncrypt and DongleDecrypt do nothing.
// - The cabinet's paths: /pm is the game's folder; the scripts it would decrypt (g5/race/data/programs_enc) are taken
//   from the decrypted copy beside it (programs_dec); its user data (g5/race/pmuser) is /pm/pmuser.
// - The controls: the cabinet board's inputs, which the game reads from its engine's I/O slots, fed each frame from
//   the loader's JVS state (controls.ini): ANALOGUE_1 steers, ANALOGUE_2 is the gas pedal, ANALOGUE_3 the brake (or
//   BUTTON_1), BUTTON_2 the view, BUTTON_3 the music, UP and DOWN the volume (and the menus), START, SERVICE, TEST and
//   the two coins.
// - The force feedback: the wheel's motor (Wheel_Set, -1..1, + turning left) as the Sega servo board's torque frames of
//   the loader's force feedback; in the menus the centring they ask for, a quarter of it; in a race the game's, with
//   its effects (bumps, crashes, off road) turned on. With FFB_TELEMETRY, effects worked out from the car are played
//   on top of it (cruisnBlastFfb.c).

#include <windows.h>

#include <direct.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cruisnBlast.h"
#include "cruisnBlastFfb.h"
#include "../lindbergh/forceFeedback.h"
#include "../lindbergh/jvs.h"
#include "../lindbergh/netOutputs.h"
#include "../../input/sdlInput.h"
#include "../../agent/agent.h"
#include "../../log/log.h"
#include "../../patching/flowControl.h"
#include "../../redirections/filesystemShared.h"
#include "../../redirections/writeDir.h"
#include "../../redirections/lanLink.h"
#include "../../config/config.h"
#include "../../graphics/renderScale.h"
#include <wincrypt.h>

extern uint32_t gId;

static char gameDir[1024];

// --- the controls: the engine's I/O slots (io_input_digital and analog) of the cabinet board

enum
{
    CB_IO_COIN0 = 0x14c,
    CB_IO_COIN1 = 0x14d,
    CB_IO_DIAG = 0x150,
    CB_IO_SERVICE = 0x151,
    CB_IO_VOL_UP = 0x152, // also the menus' up
    CB_IO_VOL_DOWN = 0x153,
    CB_IO_START0 = 0x154,
    CB_IO_BRAKE = 0x155,
    CB_IO_VIEW = 0x156,
    CB_IO_TUNES = 0x159,
    CB_IO_KEYPAD0 = 0x167, // the PIN pad: 0..9, then * and #, to 0x172
    CB_IO_WHEEL = 0x173,
    CB_IO_GAS = 0x174,
};

typedef struct // the engine's digital slot
{
    uint32_t unused;
    uint32_t pressed;  // became held this frame
    uint32_t released; // stopped being held this frame
    uint32_t heldTime;
    uint32_t pressCount;
    uint32_t releaseCount;
    uint32_t raw;
    uint32_t rawCount;
} IoDigital;

static void *(*ioGetInputAnalog)(int id);
static void *(*ioGetInputDigital)(int id);
static void (*ioInputAnalogUpdate)(void *slot, float raw);
static int (*ioLoopOrig)(int dt);
static volatile uint32_t *ioNewData;

// The previous state is kept here, not read back from the slot: the game's own I/O drivers (io_loop, before
// ioLoopHook) write the slots too, without the cabinet, so a held key read back from them looked newly pressed at
// every loop (the PIN pad entering a digit each frame)
static IoDigital ioDigitalLast[CB_IO_GAS + 1];

static void ioDigitalSet(int id, int dt, int held)
{
    IoDigital *slot = ioGetInputDigital(id);
    if (!slot || id < 0 || id > CB_IO_GAS)
        return;
    IoDigital old = ioDigitalLast[id], now = old;
    now.pressed = !old.pressed && !old.heldTime && held;
    now.released = !old.released && old.heldTime && !held;
    now.heldTime = held ? old.heldTime + dt + now.pressed : 0;
    now.raw = held;
    now.pressCount += now.pressed;
    now.releaseCount += now.released;
    now.rawCount += held >= (int)old.raw ? held - old.raw : held + (0x100 - old.raw);
    now.unused = slot->unused;
    ioDigitalLast[id] = now;
    *slot = now;
}

static void ioAnalogSet(int id, int raw)
{
    void *slot = ioGetInputAnalog(id);
    if (slot)
        ioInputAnalogUpdate(slot, (float)raw);
}

// A coin, a count in the JVS state: each one a press of the coin switch held 80 ms, then as long released
typedef struct
{
    int seen, held;
    ULONGLONG until;
} CoinPulse;

static int coinPulse(CoinPulse *p, int count)
{
    ULONGLONG now = GetTickCount64();
    if (now < p->until)
        return p->held;
    if (p->held)
    {
        p->held = 0;
        p->until = now + 80;
        return 0;
    }
    if (count > p->seen)
    {
        p->seen++;
        p->held = 1;
        p->until = now + 80;
        return 1;
    }
    p->seen = count < p->seen ? count : p->seen;
    return 0;
}

static int ioLoopHook(int dt)
{
    int ret = ioLoopOrig(dt);
    JVSIO *io = getJVSIO();
    if (!io)
        return ret;
    int max = io->analogueMax > 0 ? io->analogueMax : 1023;
    int *sw = io->state.inputSwitch;
    ioAnalogSet(CB_IO_WHEEL, io->state.analogueChannel[0]);
    ioAnalogSet(CB_IO_GAS, io->state.analogueChannel[1]);
    ioDigitalSet(CB_IO_BRAKE, dt, io->state.analogueChannel[2] > max / 2 || (sw[PLAYER_1] & BUTTON_1));
    ioDigitalSet(CB_IO_VIEW, dt, (sw[PLAYER_1] & BUTTON_2) != 0);
    ioDigitalSet(CB_IO_TUNES, dt, (sw[PLAYER_1] & BUTTON_3) != 0);
    ioDigitalSet(CB_IO_START0, dt, (sw[PLAYER_1] & BUTTON_START) != 0);
    ioDigitalSet(CB_IO_SERVICE, dt, (sw[PLAYER_1] & BUTTON_SERVICE) != 0);
    ioDigitalSet(CB_IO_DIAG, dt, (sw[SYSTEM] & BUTTON_TEST) != 0);
    ioDigitalSet(CB_IO_VOL_UP, dt, (sw[PLAYER_1] & BUTTON_UP) != 0);
    ioDigitalSet(CB_IO_VOL_DOWN, dt, (sw[PLAYER_1] & BUTTON_DOWN) != 0);
    int keypad = sdlInputKeypad();
    for (int key = 0; key < 12; key++)
        ioDigitalSet(CB_IO_KEYPAD0 + key, dt, (keypad >> key) & 1);
    static CoinPulse coins[2];
    ioDigitalSet(CB_IO_COIN0, dt, coinPulse(&coins[0], io->state.coinCount[0]));
    ioDigitalSet(CB_IO_COIN1, dt, coinPulse(&coins[1], io->state.coinCount[1]));
    // The engine reads its slots in the frames flagged as having new data only
    if (ioNewData)
        *ioNewData = 1;
    return ret;
}

// io_new_data_present returns a flag ("mov flag, %eax", after a frame setup in some builds): that flag
static volatile uint32_t *findNewDataFlag(void)
{
    const uint8_t *code = findStaticFnAddr("io_new_data_present");
    for (int i = 0; code && i < 16; i++)
        if (code[i] == 0xa1)
            return (volatile uint32_t *)(uintptr_t) * (const uint32_t *)(code + i + 1);
    return NULL;
}

static void installControls(void)
{
    *(void **)&ioGetInputAnalog = findStaticFnAddr("io_get_input_analog");
    *(void **)&ioGetInputDigital = findStaticFnAddr("io_get_input_digital");
    *(void **)&ioInputAnalogUpdate = findStaticFnAddr("io_input_analog_update");
    ioNewData = findNewDataFlag();
    void *loop = findStaticFnAddr("io_rio_loop"); // the cabinet board's backend: after the SDL one, which clears the edges
    if (!ioGetInputAnalog || !ioGetInputDigital || !ioInputAnalogUpdate || !ioNewData || !loop)
    {
        log_error("Cruis'n Blast: the engine's input functions not found, no controls");
        return;
    }
    *(void **)&ioLoopOrig = trampolineHook(loop, (void *)ioLoopHook, 7);
    if (!ioLoopOrig)
        log_error("Cruis'n Blast: io_rio_loop not hooked, no controls");
}

// --- the force feedback: Wheel_Set's force as the servo board's torque

#define CB_WHEEL_MENU_FORCE 0x08babbac // float: the centring the menus ask for
#define CB_WHEEL_IN_RACE 0x08babbc0    // int32: 1 in a race
#define CB_WHEEL_EFFECTS 0x09c28504    // byte: the wheel effects on, which the game only clears

static void servoFrame(uint8_t command, int first, int second)
{
    uint8_t frame[4] = {command, (uint8_t)(first & 0x7F), (uint8_t)(second & 0x7F), 0};
    frame[3] = (uint8_t)((frame[0] + frame[1] + frame[2]) & 0x7F);
    netOutputsServo(frame);
    agentDriveboard(frame, 4);
    sdlFfbDriveboard(frame, 4);
}

static int wheelSet(float force)
{
    static int started = 0, inRace = 0, sent = -1000;
    if (!started)
    {
        servoFrame(0x80, 0x00, 0x01); // effects on, permanent
        servoFrame(0x81, 0x7F, 0x7F); // no cap
        servoFrame(0x83, 0x7F, 0x00); // full gain: FFB_STRENGTH and the gains scale the whole
        started = 1;
    }
    int nowInRace = *(volatile int32_t *)(uintptr_t)CB_WHEEL_IN_RACE == 1;
    if (nowInRace != inRace)
    {
        *(volatile uint8_t *)(uintptr_t)CB_WHEEL_EFFECTS = (uint8_t)nowInRace;
        inRace = nowInRace;
        force = 0.0f;
    }
    else if (!inRace)
        force = *(volatile float *)(uintptr_t)CB_WHEEL_MENU_FORCE * 0.25f; // at full strength the wheel is hard to turn
    cruisnBlastFfbSample(inRace != 0); // the car read for FFB_TELEMETRY
    if (force > 1.0f)
        force = 1.0f;
    if (force < -1.0f)
        force = -1.0f;
    int torque = (int)(force * 127.0f); // + to the left, as the servo board's 84
    if (torque != sent)
    {
        int raw = torque + 0x80;
        servoFrame(0x84, raw >> 7, raw);
        sent = torque;
    }
    return 0;
}

// --- the cabinet's paths

static const char *cbPath(const char *path, char *buffer, size_t size)
{
    static const char encrypted[] = "g5/race/data/programs_enc";
    const char *enc = strstr(path, encrypted);
    size_t encLength = sizeof(encrypted) - 1;
    if (enc && (enc[encLength] == '/' || enc[encLength] == '\0'))
    {
        snprintf(buffer, size, "%s/programs_dec%s", gameDir, enc + encLength);
        return buffer;
    }
    if (strncmp(path, "/pm", 3) == 0 && (path[3] == '/' || path[3] == '\0'))
    {
        const char *rest = path + 3;
        if (strncmp(rest, "/g5/race/pmuser", 15) == 0 && (rest[15] == '/' || rest[15] == '\0'))
            snprintf(buffer, size, "%s/pmuser%s", gameDir, rest + 15);
        else
            snprintf(buffer, size, "%s%s", gameDir, rest);
        return buffer;
    }
    if (strncmp(path, "/mnt/usbflash", 13) == 0)
    {
        snprintf(buffer, size, "%s/rawthrills/usbflash%s", gameDir, path + 13);
        return buffer;
    }
    if (strncmp(path, "/etc/udev", 9) == 0)
    {
        snprintf(buffer, size, "%s/rawthrills/udev%s", gameDir, path + 9);
        return buffer;
    }
    if (strcmp(path, "/proc/cpuinfo") == 0) // read through open: the one cruisnBlastInstall wrote
    {
        snprintf(buffer, size, "%s/rawthrills/cpuinfo", gameDir);
        return buffer;
    }
    return path;
}

// --- the link: the game's own (UDP 46500 between the cabinets of a channel, TCP to the host of a race), its address
// given by eth0 (filesystemShared.c)

// Its Network adjustment as the game saved it: three copies written together (networked.0 to 2.txt), each a header
// (0x14, its text's SHA-1, its length) and the text, "val = 1" when on
int cruisnBlastLinked(void)
{
    for (int i = 0; i < 3; i++)
    {
        char path[1100];
        snprintf(path, sizeof(path), "%s\\pmuser\\adj\\save\\net\\networked.%d.txt", gameDir[0] ? gameDir : ".", i);
        FILE *file = writeDirFopen(path, "rb");
        if (!file)
            continue;
        char line[128];
        int value = -1;
        while (value < 0 && fgets(line, sizeof(line), file))
            if (sscanf(line, "val = %d", &value) != 1)
                value = -1;
        fclose(file);
        if (value >= 0)
            return value == 1;
    }
    return 0;
}

// [Game.cruisnblast] LINK = AUTO (redirections/lanLink.c): its Network adjustment on and its machine ID (0 to 7) the
// link's number - 1, written as the game saves them (the three copies of pmuser/adj/save/net/<name>.<n>.txt: 0x14,
// the SHA-1 of the text with its final zero, its length, the text). Its own link then finds the others, a cabinet
// started later joining
static void cruisnBlastAdjWrite(const char *name, int value)
{
    char text[256];
    int length = snprintf(text, sizeof(text), "# RTDT Data Type AdjValStore\r\nname = %s\r\nversion = 0\r\ntime_set = 0\r\nval = %d\r\n",
                          name, value) + 1;
    unsigned char sha1[20] = {0};
    DWORD size = sizeof(sha1);
    HCRYPTPROV provider = 0;
    HCRYPTHASH hash = 0;
    int ok = CryptAcquireContextA(&provider, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT) &&
             CryptCreateHash(provider, CALG_SHA1, 0, 0, &hash) && CryptHashData(hash, (const BYTE *)text, (DWORD)length, 0) &&
             CryptGetHashParam(hash, HP_HASHVAL, sha1, &size, 0);
    if (hash)
        CryptDestroyHash(hash);
    if (provider)
        CryptReleaseContext(provider, 0);
    if (!ok)
    {
        log_warn("Link: AUTO: no SHA-1 for Cruis'n Blast's %s", name);
        return;
    }
    for (int i = 0; i < 3; i++)
    {
        char path[1100];
        snprintf(path, sizeof(path), "%s\\pmuser\\adj\\save\\net\\%s.%d.txt", gameDir, name, i);
        FILE *f = writeDirFopen(path, "wb");
        if (!f)
            continue;
        uint32_t header = 0x14, n = (uint32_t)length;
        fwrite(&header, 4, 1, f);
        fwrite(sha1, 1, sizeof(sha1), f);
        fwrite(&n, 4, 1, f);
        fwrite(text, 1, (size_t)length, f);
        fclose(f);
    }
}

static void cruisnBlastLinkAuto(void)
{
    if (getConfig()->lanLink != 1 || gId != CRUISN_BLAST)
        return;
    if (!lanLinkStart(8))
    {
        log_warn("Link: LINK = AUTO not applied (no network): the operator's menu decides");
        return;
    }
    cruisnBlastAdjWrite("networked", 1);
    cruisnBlastAdjWrite("machineID", lanLinkCabinet() - 1);
    log_warn("Link: AUTO: Cruis'n Blast's Network on, machine ID %d (the menu's ID %d)", lanLinkCabinet() - 1, lanLinkCabinet());
}

// The game reads its processor's speed from /proc/cpuinfo's "cpu MHz" (and stops without it): this PC's, from the
// registry, in a cpuinfo of one processor
static void writeCpuinfo(void)
{
    DWORD mhz = 3000, size = sizeof(mhz);
    HKEY key;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &key) == ERROR_SUCCESS)
    {
        RegQueryValueExA(key, "~MHz", NULL, NULL, (LPBYTE)&mhz, &size);
        RegCloseKey(key);
    }
    char path[1100];
    snprintf(path, sizeof(path), "%s\\rawthrills\\cpuinfo", gameDir);
    FILE *f = writeDirFopen(path, "wb");
    if (!f)
    {
        log_warn("Cruis'n Blast: cannot write %s", path);
        return;
    }
    fprintf(f,
            "processor\t: 0\nvendor_id\t: GenuineIntel\ncpu family\t: 6\nmodel\t\t: 60\nmodel name\t: Intel(R) Core(TM) CPU\n"
            "stepping\t: 3\ncpu MHz\t\t: %lu.000\ncache size\t: 8192 KB\nflags\t\t: fpu vme de pse tsc msr pae mce cx8 apic sep "
            "mtrr pge mca cmov pat pse36 clflush mmx fxsr sse sse2 ht pni ssse3 sse4_1 sse4_2\nbogomips\t: %lu.00\n\n",
            (unsigned long)mhz, (unsigned long)mhz * 2);
    fclose(f);
}

// --- the dongle

#define HASP_STATUS_OK 0
#define HASP_FEATURE_NOT_FOUND 1
#define HASP_MEMORY_FILE 0xfff4 // the file the game reads its dongle memory from
#define MEMORY_SIZE 128
#define DONGLE_CAB_TYPE 0x1d
#define DONGLE_FLAG 0x1e
#define DONGLE_SERIAL 0x3c
#define CAB_TYPE 4
#define CAB_SERIAL 0xc0ffee
#define SESSION_INFO "<haspid>287339817</haspid>"

static uint8_t dongleMemory[MEMORY_SIZE];
static char dongleSaved[1024];

static int haspLogin(uint32_t feature, const void *vendorCode, uint32_t *handle)
{
    (void)vendorCode;
    if (handle)
        *handle = 1;
    return feature == 0 ? HASP_STATUS_OK : HASP_FEATURE_NOT_FOUND;
}

static int haspOk(void)
{
    return HASP_STATUS_OK;
}

static int haspRead(uint32_t handle, uint32_t file, uint32_t offset, uint32_t length, void *buffer)
{
    (void)handle;
    if (file != HASP_MEMORY_FILE)
        return HASP_STATUS_OK;
    memset(buffer, 0, length);
    if (offset < MEMORY_SIZE)
        memcpy(buffer, dongleMemory + offset, length < MEMORY_SIZE - offset ? length : MEMORY_SIZE - offset);
    return HASP_STATUS_OK;
}

// Kept for the next runs: the test menu's factory setup sets its flag there, which the attract mode checks
static int haspWrite(uint32_t handle, uint32_t file, uint32_t offset, uint32_t length, const void *buffer)
{
    (void)handle;
    if (file != HASP_MEMORY_FILE || offset >= MEMORY_SIZE)
        return HASP_STATUS_OK;
    uint32_t n = length > MEMORY_SIZE - offset ? MEMORY_SIZE - offset : length;
    if (memcmp(dongleMemory + offset, buffer, n) == 0)
        return HASP_STATUS_OK;
    memcpy(dongleMemory + offset, buffer, n);
    FILE *f = writeDirFopen(dongleSaved, "wb");
    if (!f)
    {
        log_warn("Cruis'n Blast: cannot save the dongle memory in %s", dongleSaved);
        return HASP_STATUS_OK;
    }
    fwrite(dongleMemory, 1, sizeof(dongleMemory), f);
    fclose(f);
    return HASP_STATUS_OK;
}

static int haspGetSessionInfo(uint32_t handle, const char *format, char **info)
{
    (void)handle;
    (void)format;
    static char text[] = SESSION_INFO; // never freed by hasp_free below
    *info = text;
    return HASP_STATUS_OK;
}

// The dongle object's status word (+0x10) cleared: the dump's data is decrypted already
static int dongleCrypt(uint8_t *dongle)
{
    *(uint32_t *)(dongle + 0x10) = 0;
    return 0;
}

static void loadDongleMemory(void)
{
    uint32_t serial = CAB_SERIAL;
    dongleMemory[DONGLE_CAB_TYPE] = CAB_TYPE;
    dongleMemory[DONGLE_FLAG] = 1;
    memcpy(dongleMemory + DONGLE_SERIAL, &serial, sizeof(serial));
    snprintf(dongleSaved, sizeof(dongleSaved), "%s\\dongle_memory.dmp", gameDir);
    FILE *f = writeDirFopen(dongleSaved, "rb");
    if (f)
    {
        uint8_t saved[MEMORY_SIZE];
        if (fread(saved, 1, sizeof(saved), f) == sizeof(saved))
        {
            memcpy(dongleMemory, saved, sizeof(saved));
            log_info("Cruis'n Blast: dongle memory from %s", dongleSaved);
        }
        fclose(f);
    }
}

static int returnZero(void)
{
    return 0;
}

static int returnOne(void)
{
    return 1;
}

static void hook(const char *name, void *replacement)
{
    void *address = findStaticFnAddr(name);
    if (address)
        detourFunction((size_t)address, replacement);
    else
        log_warn("Cruis'n Blast: %s not found in the game", name);
}

// Ultra wide (renderScale.c: an internal resolution wider than its 16:9). Its render layers (RenderLayerRender,
// gRenderLayers) each have a camera at their start, its projection at +0x1d4 (column-major), given to the renderer
// by RenderState_SetViewProjMatrices. The 3D ones (perspective) draw the scene and its post-processing: their
// projection made that much narrower in x while it is given, more to the sides at the same height (Hor+). The others,
// orthographic, draw its 2D in pixels of its 1360x768 frame. Layer 1, though orthographic, lays the 3D layers'
// finished picture over the whole frame: left as it is (tried each layer).
// - While its HUD exists (HudDisp, from the car's choice to the race's end): the 2D's projection made as wide as the
//   frame, unstretched, and each small object (RenderState_SetModelMatrixByODR, its matrix at +0x4d0 when +0x510 is
//   set; not the bars and backgrounds scaled up from their texture) in the frame's outer quarters moved to that side
//   by the room gained: the HUD at the screen's edges. A picture over the whole frame is widened to the wide one.
// - Before it (attract, the first menus, whose pictures slide in from beyond the frame): the 2D at 16:9 in the
//   middle, the rest black. The attract movies and titles are not drawn there: still stretched to the full width.
// The game's own copies of the matrices are left as they were.
static void (*setViewProjOrig)(uint8_t *camera);
static int (*renderLayerOrig)(uint8_t *layer, int arg);
static void (*setModelOdrOrig)(uint8_t *odr);
static int (*hudExists)(void); // HudDisp::instCreated
static int (*carSelExists)(void); // CarSelectScreen2::instCreated: the car choice, shown at 16:9
static uint8_t *hudLayer;      // the 2D layer being drawn in a race, its HUD at the edges

static void setViewProjHook(uint8_t *camera)
{
    float widen = renderScaleWiden();
    float *projection = camera ? (float *)(camera + 0x1d4) : NULL;
    int perspective = projection && projection[11] == -1.0f && projection[15] == 0.0f;
    int hud = projection && hudLayer && projection[15] == 1.0f; // the layer's camera, as a copy
    if (widen == 1.0f || (!perspective && !hud))
    {
        setViewProjOrig(camera);
        return;
    }
    float saved[4] = {projection[0], projection[4], projection[8], projection[12]};
    projection[0] /= widen;
    projection[4] /= widen;
    projection[8] /= widen;
    projection[12] /= widen;
    setViewProjOrig(camera);
    projection[0] = saved[0];
    projection[4] = saved[1];
    projection[8] = saved[2];
    projection[12] = saved[3];
}

// Cars put in the Lamborghinis' places by a data mod ("2.31": the same program as 1.25, its veneno, diablo and
// countach.g5 and translation.csv replaced: a Cadillac Eldorado, Corvettes of 1959 and the Sting Ray), their driver
// still placed by the Lamborghini's seat animation (jakeanim.g5, RTCar::AddCarCharacter) and the inside view by its
// eye (RTCarCamera::NonStep's table, per car type): both too low in these taller cars. Raised here, the cars told by
// their name in translation.csv (STR_CAR_SEL2_LOGO_<car>_LINE1 no longer "Lamborghini").
#define CB_RAISE_TYPES 23
static float raiseBy[CB_RAISE_TYPES], forwardBy[CB_RAISE_TYPES]; // the driver, metres up and forward, per car type
static void *(*racerAtId)(unsigned int id);
static int (*racerCarType)(void *racer);
static void (*addCarCharacterOrig)(uint8_t *car, char *a, char *b, char *c, char *d, char *e, unsigned long seat);
static struct
{
    uint8_t *car;
    unsigned long seat;
    void *odr;
    float up, forward;
} raised[16];

static int raisedOdr(uint8_t *odr)
{
    for (int i = 0; i < 16; i++)
        if (raised[i].odr == odr && *(void **)(raised[i].car + 0xf0 + raised[i].seat * 4) == odr)
            return i;
    return -1;
}

static void addCarCharacterHook(uint8_t *car, char *a, char *b, char *c, char *d, char *e, unsigned long seat)
{
    addCarCharacterOrig(car, a, b, c, d, e, seat);
    if (!car || seat > 4)
        return;
    void *odr = *(void **)(car + 0xf0 + seat * 4);
    unsigned int id = *(unsigned int *)(car + 0xfa0);
    void *racer = id <= 0x3f ? racerAtId(id) : NULL;
    int type = racer ? racerCarType(racer) : -1;
    int known = type >= 0 && type < CB_RAISE_TYPES;
    float up = known ? raiseBy[type] : 0.0f, forward = known ? forwardBy[type] : 0.0f;
    static int next = 0;
    for (int i = 0; i < 16; i++)
        if (raised[i].odr == odr || (raised[i].car == car && raised[i].seat == seat))
            raised[i].odr = NULL; // a character made again, or another in that seat
    if (!odr || (up == 0.0f && forward == 0.0f))
        return;
    raised[next].car = car;
    raised[next].seat = seat;
    raised[next].odr = odr;
    raised[next].up = up;
    raised[next].forward = forward;
    next = (next + 1) % 16;
}

// The name of each Lamborghini place in the game's English texts (UTF-16): raised when it is no longer one
static void installRaisedCars(void)
{
    static const struct
    {
        int type;
        const char *key;
        // Metres, tried in the Eldorado: the driver's hands at the wheel, the inside view showing a strip of the
        // car's front as in the others (not through its windscreen)
        float driver, driverForward, eye, eyeForward;
    } places[] = {{16, "STR_CAR_SEL2_LOGO_DIABLO_LINE1,", 0.3f, 0.2f, 0.6f, 0.3f},
                  {17, "STR_CAR_SEL2_LOGO_VENENO_LINE1,", 0.3f, 0.2f, 0.6f, 0.3f},
                  {18, "STR_CAR_SEL2_LOGO_COUNTACH_LINE1,", 0.3f, 0.2f, 0.6f, 0.3f}};
    char path[1200];
    snprintf(path, sizeof(path), "%s\\g5\\race\\data\\translation\\english\\translation.csv", gameDir);
    FILE *file = fopen(path, "rb");
    if (!file)
        return;
    static char text[1 << 19];
    size_t length = 0;
    int c0, c1;
    while (length < sizeof(text) - 1 && (c0 = fgetc(file)) != EOF && (c1 = fgetc(file)) != EOF)
        text[length++] = c1 ? '?' : (char)c0; // UTF-16LE, the ASCII kept
    text[length] = 0;
    fclose(file);
    float eyeUp[CB_RAISE_TYPES] = {0}, eyeForward[CB_RAISE_TYPES] = {0};
    int any = 0;
    for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++)
    {
        const char *line = strstr(text, places[i].key);
        if (!line || strncmp(line + strlen(places[i].key), "Lamborghini", 11) == 0)
            continue;
        raiseBy[places[i].type] = places[i].driver;
        forwardBy[places[i].type] = places[i].driverForward;
        eyeUp[places[i].type] = places[i].eye;
        eyeForward[places[i].type] = places[i].eyeForward;
        any = 1;
        char name[64];
        sscanf(line + strlen(places[i].key), "%63[^,]", name);
        log_warn("Cruis'n Blast: car type %d is a %s, its driver and inside view moved to its seat", places[i].type, name);
    }
    if (!any)
        return;
    *(void **)&racerAtId = findStaticFnAddr("_ZN5Racer4atIdEm");
    *(void **)&racerCarType = findStaticFnAddr("_ZN5Racer7carTypeEv");
    void *add = findStaticFnAddr("_ZN5RTCar15AddCarCharacterEPcS0_S0_S0_S0_m");
    // push ebp, edi, esi, ebx; sub esp, imm32: 10 bytes
    if (racerAtId && racerCarType && add && memcmp(add, "\x55\x57\x56\x53\x81\xec", 6) == 0)
        *(void **)&addCarCharacterOrig = trampolineHook(add, (void *)addCarCharacterHook, 10);
    if (!addCarCharacterOrig)
        log_warn("Cruis'n Blast: RTCar::AddCarCharacter not hooked, the drivers left as they are");
    // The inside view's eye per car type: RTCarCamera::NonStep's "mov esi, table" (23 x, y, z; Aventador 0, 1, 0.8)
    const uint8_t *step = findStaticFnAddr("_ZN11RTCarCamera7NonStepEv");
    float *eye = step && step[0x34] == 0xbe ? *(float **)(step + 0x35) : NULL;
    if (!eye || eye[1] != 1.0f || eye[2] != 0.8f)
    {
        log_warn("Cruis'n Blast: the inside view's table not found, left as it is");
        return;
    }
    DWORD old;
    if (VirtualProtect(eye, CB_RAISE_TYPES * 3 * sizeof(float), PAGE_READWRITE, &old))
    {
        for (int type = 0; type < CB_RAISE_TYPES; type++)
        {
            eye[type * 3 + 1] += eyeUp[type];
            eye[type * 3 + 2] += eyeForward[type];
        }
        VirtualProtect(eye, CB_RAISE_TYPES * 3 * sizeof(float), old, &old);
    }
}

static void setModelOdrHook(uint8_t *odr)
{
    // A raised driver (installRaisedCars): moved up along its own up axis while its matrix is given
    int found = odr && addCarCharacterOrig && *(uint32_t *)(odr + 0x510) ? raisedOdr(odr) : -1;
    if (found >= 0)
    {
        // Along its own axes: up (the matrix's 2nd column) and forward (its 3rd)
        float *m = (float *)(odr + 0x4d0);
        float saved[3] = {m[12], m[13], m[14]};
        float shift[2] = {raised[found].up, raised[found].forward};
        for (int axis = 0; axis < 2; axis++)
        {
            const float *v = m + 4 + axis * 4;
            float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (length > 0.0f)
                for (int k = 0; k < 3; k++)
                    m[12 + k] += v[k] / length * shift[axis];
        }
        setModelOdrOrig(odr);
        m[12] = saved[0];
        m[13] = saved[1];
        m[14] = saved[2];
        return;
    }
    float *model = (odr && hudLayer && *(uint32_t *)(odr + 0x510)) ? (float *)(odr + 0x4d0) : NULL;
    float x = model ? model[12] : 0.0f, width = model ? model[0] : 0.0f, shift = 0.0f;
    if (model)
    {
        float room = 680.0f * (renderScaleWiden() - 1.0f); // on each side, in the frame's pixels
        // The HUD's pieces in its outer quarters, not its bars and backgrounds (scaled up from their texture). On the
        // right from 70 %: the car choice's paint button (x near 1010) goes with its "view" and its text
        int piece = model[0] > -4.0f && model[0] < 4.0f;
        if (piece && x < 1360.0f * 0.25f)
            shift = -room;
        else if (piece && x > 1360.0f * 0.70f)
            shift = room;
        model[12] = x + shift;
        // A picture over the whole frame (a flash, a tint): over the whole wide frame
        if ((width > 1300.0f || width < -1300.0f) && (model[5] > 700.0f || model[5] < -700.0f) && x > 640.0f && x < 720.0f)
            model[0] = width * renderScaleWiden();
    }
    setModelOdrOrig(odr);
    if (model)
    {
        model[12] = x;
        model[0] = width;
    }
}

static int renderLayerHook(uint8_t *layer, int arg)
{
    const float *projection = (const float *)(layer + 0x1d4);
    int index = (int)((layer - (uint8_t *)0x9e02c40) / 0x9cf0);
    if (renderScaleWiden() == 1.0f || projection[15] != 1.0f || index == 1)
        return renderLayerOrig(layer, arg);
    // The car choice (its HUD already made): at 16:9, its 2D in the middle as before the race and the picture shown
    // cut to its middle 16:9 (blitPresent), its 3D the game's own view there
    int carSel = carSelExists && carSelExists();
    renderScaleNarrow(carSel);
    int race = !carSel && hudExists && setModelOdrOrig && hudExists();
    if (race)
        hudLayer = layer;
    else
        renderScalePillar(1);
    int result = renderLayerOrig(layer, arg);
    hudLayer = NULL;
    renderScalePillar(0);
    return result;
}

static void installUltraWide(void)
{
    void *layerRender = findStaticFnAddr("RenderLayerRender");
    if (layerRender)
        *(void **)&renderLayerOrig = trampolineHook(layerRender, (void *)renderLayerHook, 5);
    if (!renderLayerOrig)
        log_warn("Cruis'n Blast: RenderLayerRender not hooked, the 2D stretched in ultra wide");
    void *setViewProj = findStaticFnAddr("RenderState_SetViewProjMatrices");
    if (setViewProj)
        *(void **)&setViewProjOrig = trampolineHook(setViewProj, (void *)setViewProjHook, 5);
    if (!setViewProjOrig)
        log_warn("Cruis'n Blast: RenderState_SetViewProjMatrices not hooked, no ultra wide");
    *(void **)&hudExists = findStaticFnAddr("_ZN7HudDisp11instCreatedEv");
    *(void **)&carSelExists = findStaticFnAddr("_ZN16CarSelectScreen211instCreatedEv");
    void *setModelOdr = findStaticFnAddr("RenderState_SetModelMatrixByODR");
    if (setModelOdr)
        *(void **)&setModelOdrOrig = trampolineHook(setModelOdr, (void *)setModelOdrHook, 5);
    if (!hudExists || !setModelOdrOrig)
        log_warn("Cruis'n Blast: the HUD's objects not found, kept at 16:9 in ultra wide");
}

void cruisnBlastInstall(void)
{
    if (!writeDirGameFolder(gameDir, sizeof(gameDir)) && !_getcwd(gameDir, sizeof(gameDir)))
        strcpy(gameDir, ".");
    char folder[1100];
    snprintf(folder, sizeof(folder), "%s\\rawthrills", gameDir);
    writeDirMkdir(folder);
    snprintf(folder, sizeof(folder), "%s\\rawthrills\\usbflash", gameDir);
    writeDirMkdir(folder);
    snprintf(folder, sizeof(folder), "%s\\rawthrills\\udev", gameDir);
    writeDirMkdir(folder);
    snprintf(folder, sizeof(folder), "%s\\rawthrills\\udev\\rules.d", gameDir); // its USB stick's mount rule
    writeDirMkdir(folder);
    sharedSetPathRewrite(cbPath);
    writeCpuinfo();
    cruisnBlastLinkAuto();

    loadDongleMemory();
    hook("hasp_login", haspLogin);
    hook("hasp_logout", haspOk);
    hook("hasp_read", haspRead);
    hook("hasp_write", haspWrite);
    hook("hasp_get_sessioninfo", haspGetSessionInfo);
    hook("hasp_free", haspOk);
    hook("DongleEncrypt", dongleCrypt);
    hook("DongleDecrypt", dongleCrypt);
    hook("DongleWriteLoop", haspOk);
    hook("DongleNoise", haspOk);
    hook("DongleWriteHLFeature", haspOk);
    // The cabinet's boards: the wheel's driver board on the parallel port (its motor, Wheel_Set, the force feedback's),
    // and the USB I/O board (RIO), whose thread and reports are left out: their inputs come from the loader's
    hook("Wheel_Set", (void *)wheelSet);
    cruisnBlastFfbInstall();
    installControls();
    installUltraWide();
    installRaisedCars();
    static const char *const wheel[] = {"Wheel_Init",      "Wheel_EnablePWM",  "Wheel_DisablePWM", "Wheel_Shutdown", "Wheel_EnableWDT",
                                        "Wheel_DisableWDT", "Wheel_TwiddleWDT", "Wheel_SetData",    "Wheel_SetControl"};
    for (size_t i = 0; i < sizeof(wheel) / sizeof(wheel[0]); i++)
        hook(wheel[i], returnZero);
    hook("pmrt_usb_open", returnOne);
    static const char *const usb[] = {"pmrt_usb_interrupt_read", "pmrt_usb_interrupt_write", "pmrt_usb_control_xfr", "io_usbdev_init",
                                      "read_thread_func",        "parse_in_report",          "RIO_FileLog"};
    for (size_t i = 0; i < sizeof(usb) / sizeof(usb[0]); i++)
        hook(usb[i], returnZero);
    // The IR guns' camera manager (other Raw Thrills games' guns, through FTDI and libusb): none on this cabinet, its
    // thread ends at once
    hook("cmgr_thread_main", returnZero);
    // The dump's file-backed stand-ins of hasp_read, hasp_write and hasp_get_sessioninfo, which it calls in their place
    detourFunction(0x0804829a, haspRead);
    detourFunction(0x0804833c, haspWrite);
    detourFunction(0x0804842a, haspGetSessionInfo);
    log_info("Cruis'n Blast: dongle and paths in %s", gameDir);
}
