// [Network] LINK_ID and LINK_CABINETS written into each linking game's own settings, as its test menu writes them: one
// set of files for every cabinet, the cabinet told apart by the launcher. The layouts are described in
// docs/Link-Cabinets.md.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "linkSettings.h"
#include "../../config/config.h"
#include "../../log/log.h"
#include "../../redirections/filesystemShared.h"
#include "../../redirections/writeDir.h"

// --- the files

static unsigned char *loadFile(const char *path, long *size)
{
    FILE *f = writeDirFopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = *size > 0 ? malloc((size_t)*size) : NULL;
    if (data && fread(data, 1, (size_t)*size, f) != (size_t)*size)
    {
        free(data);
        data = NULL;
    }
    fclose(f);
    return data;
}

static bool saveFile(const char *path, const unsigned char *data, long size)
{
    FILE *f = writeDirFopen(path, "wb");
    if (!f)
        return false;
    bool done = fwrite(data, 1, (size_t)size, f) == (size_t)size;
    return fclose(f) == 0 && done;
}

// --- SEGA's blocks: a CRC-32 (reflected, 0xEDB88320, from 0xFFFFFFFF, no final XOR) of the block after it, stored
// little-endian in its first four bytes; each block twice

static uint32_t segaCrc(const unsigned char *data, long from, long to)
{
    uint32_t crc = 0xFFFFFFFF;
    for (long i = from; i < to; i++)
    {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320 & (0u - (crc & 1)));
    }
    return crc;
}

static uint32_t get32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
    p[2] = (unsigned char)(value >> 16);
    p[3] = (unsigned char)(value >> 24);
}

typedef struct
{
    long at, from, to; // the CRC's place, the bytes it covers
} SegaBlock;

typedef enum
{
    FIELD_BYTE,
    FIELD_INT32,
    FIELD_SEAT // Initial D 5: the seat in the low bits, SERVER BOX's bit 7 kept
} FieldKind;

typedef struct
{
    long offset;
    FieldKind kind;
} SegaField;

typedef struct
{
    const char *what;     // its name in the log
    long minimumSize;     // the file holds both blocks
    SegaBlock blocks[2];
    SegaField id[2];      // the cabinet's number, in each block
    int idBase;           // what the first cabinet is stored as (0 or 1)
    int idMaximum;        // the last cabinet the game knows
    bool seatPairs;       // Initial D: seats 1 and 2 of a pair, cabinets 3 and 4 a second pair
    SegaField total[2];   // how many cabinets, in each block; offset 0: none
} SegaLayout;

static void putField(unsigned char *data, const SegaField *field, int value)
{
    if (field->kind == FIELD_INT32)
        put32(data + field->offset, (uint32_t)value);
    else if (field->kind == FIELD_SEAT)
        data[field->offset] = (unsigned char)((data[field->offset] & 0x80) | value);
    else
        data[field->offset] = (unsigned char)value;
}

// The game's settings file with this cabinet's number and the link's size, each block's CRC made again. A file that is
// not there, too short or whose blocks do not check is left: the game would set itself back to its defaults anyway
static void applySega(const char *path, const SegaLayout *layout, int id, int cabinets)
{
    long size = 0;
    unsigned char *data = loadFile(path, &size);
    if (!data || size < layout->minimumSize)
    {
        log_warn("Link: %s has no %s settings yet (set it once in the test menu): LINK_ID and LINK_CABINETS not written",
                 path, layout->what);
        free(data);
        return;
    }
    for (int b = 0; b < 2; b++)
    {
        if (segaCrc(data, layout->blocks[b].from, layout->blocks[b].to) != get32(data + layout->blocks[b].at))
        {
            log_warn("Link: %s's %s settings do not check: LINK_ID and LINK_CABINETS not written", path, layout->what);
            free(data);
            return;
        }
    }
    unsigned char *before = malloc((size_t)size);
    if (before)
        memcpy(before, data, (size_t)size);
    if (id > 0)
    {
        int stored = layout->seatPairs ? (id - 1) % 2 + 1 : id - 1 + layout->idBase;
        for (int b = 0; b < 2; b++)
            putField(data, &layout->id[b], stored);
    }
    if (cabinets > 0 && layout->total[0].offset)
        for (int b = 0; b < 2; b++)
            putField(data, &layout->total[b], cabinets);
    for (int b = 0; b < 2; b++)
        put32(data + layout->blocks[b].at, segaCrc(data, layout->blocks[b].from, layout->blocks[b].to));
    if (before && memcmp(before, data, (size_t)size) != 0)
    {
        if (saveFile(path, data, size))
        {
            char total[32] = "";
            if (cabinets > 0 && layout->total[0].offset)
                snprintf(total, sizeof(total), ", %d in the link", cabinets);
            char cabinet[32] = "its number kept";
            if (id > 0)
                snprintf(cabinet, sizeof(cabinet), "cabinet %d", id);
            log_warn("Link: %s written to %s (%s%s)", layout->what, path, cabinet, total);
        }
        else
            log_warn("Link: %s could not be written: LINK_ID and LINK_CABINETS not applied", path);
    }
    free(before);
    free(data);
}

// OutRun 2 SP SDX's GAME ASSIGNMENTS (EEPROM, block "SBMB"): TOTAL MACHINE and LINK ID 1 to 4; GROUP left as set
static const SegaLayout outrunLayout = {"OutRun 2's LINK ID and TOTAL MACHINE", 0x109C,
                                        {{0x1000, 0x1004, 0x104C}, {0x1050, 0x1054, 0x109C}},
                                        {{0x1013, FIELD_BYTE}, {0x1063, FIELD_BYTE}}, 1, 4, false,
                                        {{0x1012, FIELD_BYTE}, {0x1062, FIELD_BYTE}}};
// Hummer Extreme's GAME ASSIGNMENTS (SRAM): LINK ID - 1 and TOTAL MACHINE, 32-bit
static const SegaLayout hummerLayout = {"Hummer's LINK ID and TOTAL MACHINE", 0xE1B8,
                                        {{0xC000, 0xC004, 0xD0DC}, {0xD0DC, 0xD0E0, 0xE1B8}},
                                        {{0xC048, FIELD_INT32}, {0xD124, FIELD_INT32}}, 0, 4, false,
                                        {{0xC04C, FIELD_INT32}, {0xD128, FIELD_INT32}}};
// SEGA Race TV's CABINET ID (EEPROM, records "R_TV 00" and "01"): 0 the MAIN, 1 to 3 the SUBs; no total
static const SegaLayout raceTvLayout = {"Race TV's CABINET ID", 0x1208,
                                        {{0x1140, 0x1144, 0x1188}, {0x11C0, 0x11C4, 0x1208}},
                                        {{0x1158, FIELD_INT32}, {0x11D8, FIELD_INT32}}, 0, 4, false, {{0}, {0}}};
// Initial D 4 Export's SEAT (EEPROM): 1P or 2P of a pair
static const SegaLayout id4Layout = {"Initial D 4's SEAT", 0x10E8,
                                     {{0x1000, 0x1004, 0x1074}, {0x1074, 0x1078, 0x10E8}},
                                     {{0x102F, FIELD_BYTE}, {0x10A3, FIELD_BYTE}}, 1, 8, true, {{0}, {0}}};
// Initial D 5 Export's SEAT (EEPROM): 1P or 2P (A1 or A2 with a Server Box) of a pair, its SERVER BOX bit kept
static const SegaLayout id5Layout = {"Initial D 5's SEAT", 0x10E0,
                                     {{0x1000, 0x1004, 0x1070}, {0x1070, 0x1074, 0x10E0}},
                                     {{0x102F, FIELD_SEAT}, {0x109F, FIELD_SEAT}}, 1, 8, true, {{0}, {0}}};
// R-Tuned's LINK SETTING (SRAM): LINK ID and the number of cabinets, 1 to 4
static const SegaLayout rtunedLayout = {"R-Tuned's LINK ID and cabinets", 0x2C000,
                                        {{0xC000, 0xC004, 0x1C000}, {0x1C000, 0x1C004, 0x2C000}},
                                        {{0xC011, FIELD_BYTE}, {0x1C011, FIELD_BYTE}}, 1, 4, false,
                                        {{0xC019, FIELD_BYTE}, {0x1C019, FIELD_BYTE}}};

// --- Cruis'n Blast's adjustments: pmuser/adj/save/<group>/<name>.N.txt, three copies of a text ("val = ...") behind
// its SHA-1: 20 (32-bit), the SHA-1 of the text with its final NUL, the text's length (32-bit), the text

typedef struct
{
    uint32_t h[5];
    uint64_t length;
    unsigned char block[64];
    int used;
} Sha1;

static uint32_t rol(uint32_t x, int n)
{
    return x << n | x >> (32 - n);
}

static void sha1Block(Sha1 *s)
{
    uint32_t w[80];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)s->block[4 * i] << 24 | (uint32_t)s->block[4 * i + 1] << 16 | (uint32_t)s->block[4 * i + 2] << 8 |
               s->block[4 * i + 3];
    for (int i = 16; i < 80; i++)
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4];
    for (int i = 0; i < 80; i++)
    {
        uint32_t f, k;
        if (i < 20)
            f = (b & c) | (~b & d), k = 0x5A827999;
        else if (i < 40)
            f = b ^ c ^ d, k = 0x6ED9EBA1;
        else if (i < 60)
            f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDC;
        else
            f = b ^ c ^ d, k = 0xCA62C1D6;
        uint32_t t = rol(a, 5) + f + e + k + w[i];
        e = d, d = c, c = rol(b, 30), b = a, a = t;
    }
    s->h[0] += a, s->h[1] += b, s->h[2] += c, s->h[3] += d, s->h[4] += e;
}

static void sha1(const unsigned char *data, size_t size, unsigned char out[20])
{
    Sha1 s = {{0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0}, 0, {0}, 0};
    for (size_t i = 0; i < size; i++)
    {
        s.block[s.used++] = data[i];
        if (s.used == 64)
            sha1Block(&s), s.used = 0;
    }
    s.length = (uint64_t)size * 8;
    s.block[s.used++] = 0x80;
    if (s.used > 56)
    {
        while (s.used < 64)
            s.block[s.used++] = 0;
        sha1Block(&s), s.used = 0;
    }
    while (s.used < 56)
        s.block[s.used++] = 0;
    for (int i = 7; i >= 0; i--)
        s.block[s.used++] = (unsigned char)(s.length >> (8 * i));
    sha1Block(&s);
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 4; j++)
            out[4 * i + j] = (unsigned char)(s.h[i] >> (24 - 8 * j));
}

// One adjustment's three copies set to value, as the game writes them (its operator's menu): written only when the
// copy the game reads first does not already hold it
static void applyCruisnBlastAdjustment(const char *name, int value)
{
    char path[160], text[256];
    long size = 0;
    snprintf(path, sizeof(path), "pmuser/adj/save/net/%s.0.txt", name);
    unsigned char *data = loadFile(path, &size);
    char wanted[16];
    snprintf(wanted, sizeof(wanted), "val = %d\r\n", value);
    bool already = false;
    if (data && size > 28 && get32(data) == 20 && (long)get32(data + 24) == size - 28)
        for (long i = 28; !already && i + (long)strlen(wanted) <= size; i++)
            already = memcmp(data + i, wanted, strlen(wanted)) == 0;
    if (already)
    {
        free(data);
        return;
    }
    free(data);
    int length = snprintf(text, sizeof(text), "# RTDT Data Type AdjValStore\r\nname = %s\r\nversion = 0\r\ntime_set = %lld\r\n%s",
                          name, (long long)time(NULL), wanted);
    length++; // its final NUL is part of it
    unsigned char file[300];
    put32(file, 20);
    sha1((const unsigned char *)text, (size_t)length, file + 4);
    put32(file + 24, (uint32_t)length);
    memcpy(file + 28, text, (size_t)length);
    bool done = true;
    for (int copy = 0; copy < 3; copy++)
    {
        snprintf(path, sizeof(path), "pmuser/adj/save/net/%s.%d.txt", name, copy);
        done = saveFile(path, file, 28 + length) && done;
    }
    if (done)
        log_warn("Link: Cruis'n Blast's %s set to %d (pmuser/adj/save/net)", name, value);
    else
        log_warn("Link: Cruis'n Blast's %s could not be written", name);
}

// --- Gaelco's switch.bin (/home/save0 and /home/save1 of the game's disk image): its settings, behind a 32-bit sum of
// the bytes after the first 16, each one signed, at 0x0C

static void applyGaelco(const char *what, long offset, int value)
{
    for (int save = 0; save < 2; save++)
    {
        char linuxPath[64], path[1024];
        snprintf(linuxPath, sizeof(linuxPath), "/home/save%d/switch.bin", save);
        ConvertPath(path, linuxPath, sizeof(path));
        long size = 0;
        unsigned char *data = loadFile(path, &size);
        uint32_t sum = 0;
        for (long i = 16; data && i < size; i++)
            sum += (uint32_t)(int32_t)(signed char)data[i];
        if (!data || size < offset + 4 || sum != get32(data + 0x0C))
        {
            if (data || save == 0)
                log_warn("Link: %s has no valid settings (set them once in the test menu): %s not written", linuxPath, what);
            free(data);
            continue;
        }
        if ((int)get32(data + offset) != value)
        {
            for (int i = 0; i < 4; i++)
                sum -= (uint32_t)(int32_t)(signed char)data[offset + i];
            put32(data + offset, (uint32_t)value);
            for (int i = 0; i < 4; i++)
                sum += (uint32_t)(int32_t)(signed char)data[offset + i];
            put32(data + 0x0C, sum);
            if (saveFile(path, data, size))
                log_warn("Link: %s set to %d in %s", what, value, linuxPath);
            else
                log_warn("Link: %s could not be written", linuxPath);
        }
        free(data);
    }
}

// --- Namco's test menus

// testmode_game_options.bin (Dead Heat, Maximum Heat 3D, Dead Heat Riders), in save0 and save1: PCB ID, TOTAL
// MACHINES, a flag and NET GROUP as 32-bit integers, between two copies of their CRC-16/ARC
static uint16_t crc16Arc(const unsigned char *data, int size)
{
    uint16_t crc = 0;
    for (int i = 0; i < size; i++)
    {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}

static void applyNamcoOptions(const char *what, int id, int cabinets)
{
    for (int save = 0; save < 2; save++)
    {
        char path[64];
        snprintf(path, sizeof(path), "save%d/testmode/testmode_game_options.bin", save);
        long size = 0;
        unsigned char *data = loadFile(path, &size);
        uint16_t crc = data && size == 20 ? crc16Arc(data + 2, 16) : 0;
        if (!data || size != 20 || (data[0] | data[1] << 8) != crc || (data[18] | data[19] << 8) != crc)
        {
            log_warn("Link: %s has no valid settings (set them once in the test menu): %s not written", path, what);
            free(data);
            continue;
        }
        unsigned char before[20];
        memcpy(before, data, 20);
        if (id > 0)
            put32(data + 2, (uint32_t)id);
        if (cabinets > 0)
            put32(data + 6, (uint32_t)cabinets);
        crc = crc16Arc(data + 2, 16);
        data[0] = data[18] = (unsigned char)crc;
        data[1] = data[19] = (unsigned char)(crc >> 8);
        if (memcmp(before, data, 20) != 0)
        {
            if (saveFile(path, data, 20))
                log_warn("Link: %s written to %s (PCB ID %d)", what, path, (int)get32(data + 2));
            else
                log_warn("Link: %s could not be written", path);
        }
        free(data);
    }
}

// A Lua settings line "key = value" set to value in text (its own buffer, grown as needed): false when there is none
static bool setLuaText(char **text, const char *key, const char *value)
{
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "%s = ", key);
    size_t keyLength = strlen(pattern);
    for (char *line = *text; line && *line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL)
    {
        if (strncmp(line, pattern, keyLength) != 0)
            continue;
        char *start = line + keyLength, *end = start;
        while (*end && *end != '\r' && *end != '\n')
            end++;
        size_t offset = (size_t)(start - *text), tail = strlen(end);
        char *grown = malloc(offset + strlen(value) + tail + 1);
        if (!grown)
            return false;
        memcpy(grown, *text, offset);
        strcpy(grown + offset, value);
        strcat(grown, end);
        free(*text);
        *text = grown;
        return true;
    }
    return false;
}

static bool setLuaValue(char **text, const char *key, int value)
{
    char number[16];
    snprintf(number, sizeof(number), "%d", value);
    return setLuaText(text, key, number);
}

static int luaValue(const char *text, const char *key)
{
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "%s = ", key);
    const char *at = strstr(text, pattern);
    if (!at)
        return 0;
    at += strlen(pattern);
    if (strncmp(at, "TRUE", 4) == 0)
        return 1;
    return atoi(at);
}

// Maximum Tune 3 and 3DX+'s testmode.lua, plain text: PcbId and TotalMachine from 0
static void applyMaximumTune(const char *path, int id, int cabinets)
{
    long size = 0;
    unsigned char *data = loadFile(path, &size);
    char *text = data ? malloc((size_t)size + 1) : NULL;
    if (!text)
    {
        log_warn("Link: %s is not there yet (set it once in the test menu): PcbId and TotalMachine not written", path);
        free(data);
        return;
    }
    memcpy(text, data, (size_t)size);
    text[size] = 0;
    char *before = strdup(text);
    bool found = (id <= 0 || setLuaValue(&text, "PcbId", id - 1)) && (cabinets <= 0 || setLuaValue(&text, "TotalMachine", cabinets - 1));
    if (!found)
        log_warn("Link: %s has no PcbId or TotalMachine: not written", path);
    else if (before && strcmp(before, text) != 0)
    {
        if (saveFile(path, (const unsigned char *)text, (long)strlen(text)))
            log_warn("Link: Maximum Tune's PcbId and TotalMachine written to %s (cabinet %d)", path, id);
        else
            log_warn("Link: %s could not be written", path);
    }
    free(before);
    free(text);
    free(data);
}

// What a first start alone saves (nirinSingleByDefault)
static const char nirinAlone[] = "--define\nTRUE = 1\nFALSE = 0\nPCB_ID = 1\nIS_BATTLE = FALSE\nGAME_DIFFICULTY = 1\n"
                                 "LAP = 3\nSELECT_TIME = 1\nCHECK_SUM = 6\n";

// Nirin's testmode_game.lua, in save0 and save1: PCB_ID, and CHECK_SUM the sum of its values, between two copies of a
// 16-bit sum of the text's bytes, each one signed. OPERATION TYPE (IS_BATTLE) follows LINK_CABINETS; without it the
// test menu's choice is kept, but not the loader's own SINGLE, with which the cabinet never links (the same SINGLE
// chosen in the menu cannot be told from it: LINK_CABINETS = 1 keeps it)
static void applyNirin(int id, int cabinets)
{
    for (int save = 0; save < 2; save++)
    {
        char path[64];
        snprintf(path, sizeof(path), "save%d/testmode/testmode_game.lua", save);
        long size = 0;
        unsigned char *data = loadFile(path, &size);
        uint16_t sum = 0;
        for (long i = 2; data && i < size - 2; i++)
            sum = (uint16_t)(sum + (signed char)data[i]);
        if (!data || size < 8 || (data[0] | data[1] << 8) != sum || (data[size - 2] | data[size - 1] << 8) != sum)
        {
            log_warn("Link: %s has no valid settings (set them once in the test menu): PCB_ID not written", path);
            free(data);
            continue;
        }
        char *text = malloc((size_t)size - 3);
        memcpy(text, data + 2, (size_t)size - 4);
        text[size - 4] = 0;
        char *before = strdup(text);
        bool link = cabinets > 1 || (cabinets <= 0 && strcmp(text, nirinAlone) == 0);
        bool done = (id <= 0 || setLuaValue(&text, "PCB_ID", id)) &&
                    (!(link || cabinets == 1) || setLuaText(&text, "IS_BATTLE", link ? "TRUE" : "FALSE")) &&
                    setLuaValue(&text, "CHECK_SUM",
                                luaValue(text, "PCB_ID") + luaValue(text, "IS_BATTLE") + luaValue(text, "GAME_DIFFICULTY") +
                                    luaValue(text, "LAP") + luaValue(text, "SELECT_TIME"));
        if (done && before && strcmp(before, text) != 0)
        {
            long length = (long)strlen(text);
            unsigned char *file = malloc((size_t)length + 4);
            memcpy(file + 2, text, (size_t)length);
            sum = 0;
            for (long i = 0; i < length; i++)
                sum = (uint16_t)(sum + (signed char)text[i]);
            file[0] = file[length + 2] = (unsigned char)sum;
            file[1] = file[length + 3] = (unsigned char)(sum >> 8);
            if (saveFile(path, file, length + 4))
                log_warn("Link: Nirin's PCB_ID %d, OPERATION TYPE %s written to %s", luaValue(text, "PCB_ID"),
                         luaValue(text, "IS_BATTLE") ? "MULTI" : "SINGLE", path);
            else
                log_warn("Link: %s could not be written", path);
            free(file);
        }
        free(before);
        free(text);
        free(data);
    }
}

// Whether a copy of Nirin's testmode_game.lua has both its sums right
static bool nirinSettingsValid(const char *path)
{
    long size = 0;
    unsigned char *data = loadFile(path, &size);
    uint16_t sum = 0;
    for (long i = 2; data && i < size - 2; i++)
        sum = (uint16_t)(sum + (signed char)data[i]);
    bool valid = data && size >= 8 && (data[0] | data[1] << 8) == sum && (data[size - 2] | data[size - 1] << 8) == sum;
    free(data);
    return valid;
}

// Nirin started alone for the first time: without saved settings it takes data/save/testmode/testmode_game.lua, which
// says OPERATION TYPE MULTI (IS_BATTLE), and "LINK ERROR, NETWORK TIMED OUT" stays over its whole attract. The same
// settings with SINGLE, saved as its test menu does; settings already saved are left as they are
static void nirinSingleByDefault(void)
{
    if (nirinSettingsValid("save0/testmode/testmode_game.lua") || nirinSettingsValid("save1/testmode/testmode_game.lua"))
        return;
    unsigned char file[sizeof(nirinAlone) + 3];
    const long length = (long)sizeof(nirinAlone) - 1;
    uint16_t sum = 0;
    for (long i = 0; i < length; i++)
        sum = (uint16_t)(sum + (signed char)nirinAlone[i]);
    memcpy(file + 2, nirinAlone, (size_t)length);
    file[0] = file[length + 2] = (unsigned char)sum;
    file[1] = file[length + 3] = (unsigned char)(sum >> 8);
    for (int save = 0; save < 2; save++)
    {
        char path[64];
        snprintf(path, sizeof(path), "save%d", save);
        sharedMkdir(path, 0755);
        snprintf(path, sizeof(path), "save%d/testmode", save);
        sharedMkdir(path, 0755);
        snprintf(path, sizeof(path), "save%d/testmode/testmode_game.lua", save);
        if (saveFile(path, file, length + 4))
            log_info("Nirin: no saved settings, OPERATION TYPE SINGLE written to %s", path);
        else
            log_warn("Nirin: %s could not be written", path);
    }
}

// --- the games

void linkSettingsApply(void)
{
    EmulatorConfig *config = getConfig();
    int id = config->linkId, cabinets = config->linkCabinets;
    if (config->crc32 == NIRIN && id <= 0)
        nirinSingleByDefault();
    if (id <= 0 && cabinets <= 0)
        return;

    const SegaLayout *layout = NULL;
    const char *path = config->eepromPath;
    switch (config->crc32)
    {
        case OUTRUN_2_SP_SDX_SBMB:
        case OUTRUN_2_SP_SDX_SBMB_REVA:
        case OUTRUN_2_SP_SDX_SBMB_REVA_TEST:
        case OUTRUN_2_SP_SDX_SBMB_REVA_TEST2:
            layout = &outrunLayout;
            break;
        case HUMMER_EXTREME_SBST:
            layout = &hummerLayout, path = config->sramPath;
            break;
        case SEGA_RACE_TV_SBPF:
            layout = &raceTvLayout;
            break;
        case INITIALD_4_EXP_SBNK_REVD:
            layout = &id4Layout;
            break;
        case INITIALD_5_EXP20_SBTS:
            layout = &id5Layout;
            break;
        case R_TUNED_SBQW:
            layout = &rtunedLayout, path = config->sramPath;
            break;
        case CRUISN_BLAST:
            if (id > 0 && id <= 8)
                applyCruisnBlastAdjustment("machineID", id - 1);
            else if (id > 8)
                log_warn("Link: LINK_ID %d: Cruis'n Blast's machine IDs go from 1 to 8", id);
            if (cabinets > 0)
                applyCruisnBlastAdjustment("networked", cabinets > 1);
            return;
        case DEAD_HEAT_US:
        case MAXIMUM_HEAT_3D:
        case DEAD_HEAT_RIDERS:
            // PCB ID and TOTAL MACHINES 1 to 4, the same total on every cabinet; Dead Heat Riders' total stays 4 (its menu
            // sets it so): it links the cabinets there are after its start's wait
            if (id > 4 || cabinets > 4)
                log_warn("Link: LINK_ID %d or LINK_CABINETS %d: this Namco game links 4 cabinets", id, cabinets);
            else
                applyNamcoOptions("the PCB ID and TOTAL MACHINES", id, config->crc32 == DEAD_HEAT_RIDERS ? 0 : cabinets);
            return;
        case WANGAN_MIDNIGHT_MT3:
        case WANGAN_MIDNIGHT_MT3DX:
            if (id > 4 || cabinets > 4)
                log_warn("Link: LINK_ID %d or LINK_CABINETS %d: Maximum Tune links 4 cabinets", id, cabinets);
            else
                applyMaximumTune(config->crc32 == WANGAN_MIDNIGHT_MT3 ? "tmp/data/testmode.lua" : "tmp/data/etc/testmode.lua", id,
                                 cabinets);
            return;
        case NIRIN:
            // PCB_ID 1 to 4, the cabinet's address IP_CAB<PCB_ID>; no total, OPERATION TYPE MULTI for more than one
            if (id > 4)
                log_warn("Link: LINK_ID %d: Nirin links 4 cabinets", id);
            else
                applyNirin(id, cabinets);
            return;
        case GAELCO_TUNING_RACE:
            // Link mode 1 to 4: the cabinet's number (0 no link); the race's master is the first in the menu
            if (id > 4)
                log_warn("Link: LINK_ID %d: Championship Tuning Race links 4 cabinets", id);
            else if (id > 0)
                applyGaelco("Tuning Race's link mode", 0x6C, id);
            return;
        case TOKYO_COP:
            // Link mode 1 the master, 2 the slave (which connects to the master's address, set in the same menu)
            if (id > 2)
                log_warn("Link: LINK_ID %d: Tokyo Cop links 2 cabinets", id);
            else if (id > 0)
                applyGaelco("Tokyo Cop's link mode", 0x38, id);
            return;
        default:
            log_info("Link: LINK_ID and LINK_CABINETS are not written for this game (its test menu sets them)");
            return;
    }
    if (id > layout->idMaximum || (cabinets > 4 && layout->total[0].offset))
    {
        log_warn("Link: LINK_ID %d or LINK_CABINETS %d is more than %s allows: not written", id, cabinets, layout->what);
        return;
    }
    applySega(path, layout, id, cabinets);
}
