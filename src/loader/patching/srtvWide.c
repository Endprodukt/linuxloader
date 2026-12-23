// SEGA Race TV drawn wider than its 4:3 (16:9, 21:9), [Display] ASPECT_RATIO: the 3D view shows more on the sides
// (Hor+), the 2D keeps its 4:3 shape in the middle.
#include <glad/gl.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "../config/config.h"
#include "../graphics/blitStretching.h"
#include "../graphics/renderScale.h"
#include "../log/log.h"
#include "flowControl.h"
#include "srtvWide.h"

extern int gWidth;
extern int gHeight;


static float wideAspect = 4.0f / 3.0f; // the frame's W / H
static float wideScale = 1.0f;         // the frame's width in 4:3 widths

// nnMakePerspectiveMatrix(matrix, fovy (65536 a turn), aspect, near, far): m[0] = cot(fovy / 2) / aspect, the vertical
// field of view kept, so a wider aspect only adds to the sides
typedef void (*PerspectiveFn)(float *matrix, int fovy, float aspect, float zNear, float zFar);
static PerspectiveFn perspectiveOri;

static void perspectiveWide(float *matrix, int fovy, float aspect, float zNear, float zFar)
{
    if (fabsf(aspect - 4.0f / 3.0f) < 0.001f)
        aspect = wideAspect;
    perspectiveOri(matrix, fovy, aspect, zNear, zFar);
}

// klCEnv::SetUpDevice2D's nnMakeOrthoMatrix(matrix, left 0, right 640, bottom 480, top 0, near, far): as many units
// across as the frame is wide at that height, the 640 in the middle
typedef void (*OrthoFn)(float *matrix, float left, float right, float bottom, float top, float zNear, float zFar);
static OrthoFn orthoOri;

static void ortho2DWide(float *matrix, float left, float right, float bottom, float top, float zNear, float zFar)
{
    float margin = (right - left) * (wideScale - 1.0f) / 2.0f;
    orthoOri(matrix, left - margin, right + margin, bottom, top, zNear, zFar);
}

// --- the race's HUD at the screen's edges
// CGameScreenCtrl::Draw draws the race's HUD, one piece after the other (the speedometer, the race's and the time's
// panels, the mirror, the players' list, the driver...). Each piece's sprites are queued as klib's draw headers, taken
// one after the other from a pool (klGetDrawPrimHeader: the count used at 0x08b411b4, the headers at *0x08b411b8, 0x68
// bytes each, their matrix at +0x10) and drawn later in the 2D (640 x 480 units, the frame's middle). Each call of a
// piece is wrapped (markThunk), the pool's count before and after it noted; once the HUD is queued, the headers of the
// pieces at the screen's sides are moved out by the frame's extra width, as far from its edges as from 4:3's.
#define HUD_LEFT -1
#define HUD_NONE 0
#define HUD_RIGHT 1

typedef struct
{
    int offset;  // the call's, from CGameScreenCtrl::Draw
    int before;  // the piece's side
    int after;   // the side of what is queued between its end and the next call (the indirect calls)
    const char *name;
} HudSite;

static const HudSite hudSites[] = {
    {0x023, HUD_RIGHT, HUD_NONE, "speedometer"},     // CSpeedMeter::Draw, bottom right (the boost's gauge with it)
    {0x02e, HUD_LEFT, HUD_NONE, "car info"},         // CCarInfo::Draw
    {0x03b, HUD_RIGHT, HUD_NONE, "race info"},       // CRaceInfo::Draw: position, lap, total, top right
    {0x04a, HUD_RIGHT, HUD_LEFT, "time"},            // CTimeLimit::Draw, top right
    {0x07e, HUD_NONE, HUD_NONE, "mirror update"},    // CGameScreenCtrl::UpdateBackMirror
    {0x089, HUD_NONE, HUD_LEFT, "mirror"},           // CBackMirror::Draw; then +0x5c's pieces (virtual calls): the
                                                     // players' list and the course map, left
    {0x0fb, HUD_RIGHT, HUD_NONE, "car back area"},    // CCarBackAreaInfo::Draw
    {0x10d, HUD_NONE, HUD_NONE, "gimmick alerts"},   // CGimmickAlertObjects::Draw: the marks over the other cars
    {0x124, HUD_NONE, HUD_RIGHT, "base piece"},       // klCBasePiece::Draw; then +0x7c's (a virtual call)
    {0x13f, HUD_LEFT, HUD_NONE, "player info"},      // CPlayerInfo::Draw: the driver, bottom left
};
#define HUD_SITES (int)(sizeof(hudSites) / sizeof(hudSites[0]))

static uint8_t *hudDraw;      // CGameScreenCtrl::Draw
static void *hudTargets[HUD_SITES];
static const int *hudPoolCount;
static uint8_t *const *hudPoolBase;
static float hudShift;        // 640 units
static bool hudRace;          // the race's HUD drawn since the tasks' last draw
static bool raceFrame;        // the race's HUD drawn since the last frame's end

typedef struct
{
    int count; // the pool's
    int side;
} HudMark;
static HudMark hudMarks[2 * HUD_SITES + 2];
static int hudMarkCount;
static void *markRet;
static void *markTarget;

static int hudSiteOf(void *ret)
{
    for (int i = 0; i < HUD_SITES; i++)
        if ((uint8_t *)ret == hudDraw + hudSites[i].offset + 5)
            return i;
    return -1;
}

static void hudMark(int side)
{
    if (hudMarkCount < (int)(sizeof(hudMarks) / sizeof(hudMarks[0])))
    {
        hudMarks[hudMarkCount].count = *hudPoolCount;
        hudMarks[hudMarkCount].side = side;
        hudMarkCount++;
    }
}

static void *markBefore(void *ret)
{
    int site = hudSiteOf(ret);
    hudMark(hudSites[site].before);
    return hudTargets[site];
}

static void markAfter(void *ret)
{
    hudMark(hudSites[hudSiteOf(ret)].after);
}

static void *(*markBeforeFn)(void *) = markBefore;
static void (*markAfterFn)(void *) = markAfter;

// In place of a piece's call: its return address kept, the pool's count noted before and after the game's function,
// called with the registers and the stack as the call gave them (its arguments in eax, edx, ecx or on the stack)
#ifdef _MSC_VER
__declspec(naked) static void markThunk(void)
{
    __asm {
        pop markRet
        pushad
        push markRet
        call markBeforeFn
        add esp, 4
        mov markTarget, eax
        popad
        call markTarget
        pushad
        push markRet
        call markAfterFn
        add esp, 4
        popad
        push markRet
        ret
    }
}
#else
__attribute__((naked)) static void markThunk(void)
{
    __asm__("popl %0\n"
            "pushal\n"
            "pushl %0\n"
            "call *%2\n"
            "addl $4, %%esp\n"
            "movl %%eax, %1\n"
            "popal\n"
            "call *%1\n"
            "pushal\n"
            "pushl %0\n"
            "call *%3\n"
            "addl $4, %%esp\n"
            "popal\n"
            "pushl %0\n"
            "ret\n"
            : "+m"(markRet), "+m"(markTarget)
            : "m"(markBeforeFn), "m"(markAfterFn));
}
#endif

typedef void (*HudDrawFn)(void *screen);
static HudDrawFn hudDrawOri;

static void hudMove(float *matrix, int side)
{
    if ((side == HUD_LEFT || side == HUD_RIGHT) && matrix[14] == 0.0f)
        matrix[12] += (float)side * hudShift;
}

// A task's quad over the whole 4:3 screen: its corners, through its matrix, at 0 and 640, 0 and 480 (640 x 480
// units). Stretched to the frame's width instead of moved. The header's +0x60 is what draws it, +0x64 its data: a
// sprite's (klDrawPrimTriTex: the boost's speed lines, a klCSprAnimation) holds its vertices from +0x2c, 8 floats each
// (x, y, the colour, u, v); a plain rectangle's (klDrawPrimTri: a klCSprRect, a fade) their count and a pointer to
// them, 6 floats each (x, y, the colour)
static void *spritePrim, *rectPrim;

static bool hudFullScreen(uint8_t *header, float *matrix)
{
    const void *prim = *(void *const *)(header + 0x60);
    const float *data = *(const float **)(header + 0x64);
    if (!data)
        return false;
    const float *vertex;
    int step;
    if (rectPrim && prim == rectPrim)
    {
        vertex = *(const float *const *)((const uint8_t *)data + 4);
        step = 6;
    }
    else if (!spritePrim || prim == spritePrim)
    {
        vertex = data + 11;
        step = 8;
    }
    else
        return false;
    if (!vertex)
        return false;
    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    for (int v = 0; v < 4; v++)
    {
        const float *p = vertex + v * step;
        float x = matrix[0] * p[0] + matrix[4] * p[1] + matrix[12];
        float y = matrix[1] * p[0] + matrix[5] * p[1] + matrix[13];
        minX = fminf(minX, x);
        maxX = fmaxf(maxX, x);
        minY = fminf(minY, y);
        maxY = fmaxf(maxY, y);
    }
    if (minX > 0.5f || maxX < 639.5f || minY > 0.5f || maxY < 479.5f)
        return false;
    matrix[0] *= wideScale;
    matrix[4] *= wideScale;
    matrix[12] = matrix[12] * wideScale - hudShift;
    return true;
}

static void hudDrawWide(void *screen)
{
    hudMarkCount = 0;
    hudRace = true;
    raceFrame = true;
    hudMark(HUD_NONE);
    hudDrawOri(screen);
    hudMark(HUD_NONE);
    uint8_t *base = *hudPoolBase;
    for (int m = 0; m + 1 < hudMarkCount; m++)
        for (int h = hudMarks[m].count; h < hudMarks[m + 1].count; h++)
        {
            float *matrix = (float *)(base + h * 0x68 + 0x10);
            hudMove(matrix, hudMarks[m].side);
        }
}

static void hudInstall(void)
{
    hudDraw = (uint8_t *)findStaticFnAddr("_ZN15CGameScreenCtrl4DrawEv");
    uint8_t *getHeader = (uint8_t *)findStaticFnAddr("_ZN4klib19klGetDrawPrimHeaderENS_13klSprDrawTypeEii");
    // klGetDrawPrimHeader (.), after its 12-byte entry (its arguments to eax, edx, ecx): push esi; push ebp; mov esi, [count]; cmp esi, [end]; ...
    // imul ebp, esi, 0x68; add ebp, [base]
    uint8_t *body = getHeader ? getHeader + 0xc : NULL;
    if (!hudDraw || !body || body[0] != 0x56 || body[2] != 0x8b || body[3] != 0x35 || body[0x22] != 0x6b ||
        body[0x24] != 0x68 || body[0x25] != 0x03 || body[0x26] != 0x2d || hudDraw[0] != 0x57 || hudDraw[2] != 0x83)
    {
        log_warn("Race TV wide screen: the HUD not as expected, left in the middle");
        return;
    }
    hudPoolCount = (const int *)(uintptr_t)*(uint32_t *)(body + 4);
    hudPoolBase = (uint8_t *const *)(uintptr_t)*(uint32_t *)(body + 0x27);
    for (int i = 0; i < HUD_SITES; i++)
    {
        uint8_t *call = hudDraw + hudSites[i].offset;
        if (call[0] != 0xe8)
        {
            log_warn("Race TV wide screen: the HUD's %s not as expected, left in the middle", hudSites[i].name);
            return;
        }
        hudTargets[i] = call + 5 + *(int32_t *)(call + 1);
    }
    for (int i = 0; i < HUD_SITES; i++)
        replaceCallAtAddress((size_t)(hudDraw + hudSites[i].offset), (void *)markThunk);
    // push edi; push ebp; sub esp, 0x10: 5 bytes
    hudDrawOri = (HudDrawFn)trampolineHook(hudDraw, (void *)hudDrawWide, 5);
}

// --- the tasks' draws
// klCKernelProcessProc::Process draws each task in turn (its vtable's +0x1c: push ebx; mov eax, [ebx];
// call [eax + 0x1c], 6 bytes), then the multi draw objects (klCMultiDrawObjectManager::ExecuteDraw); both calls
// replaced, the pool's headers each queues noted
typedef struct
{
    void *draw;
    int before, after;
} TaskDraw;
static TaskDraw taskDraws[256];
static int taskDrawCount;

static void taskNote(void *draw, int before)
{
    if (taskDrawCount < (int)(sizeof(taskDraws) / sizeof(taskDraws[0])))
    {
        taskDraws[taskDrawCount].draw = draw;
        taskDraws[taskDrawCount].before = before;
        taskDraws[taskDrawCount].after = *hudPoolCount;
        taskDrawCount++;
    }
}

static void taskDraw(void *task)
{
    void (*draw)(void *) = (*(void (***)(void *))task)[7];
    int before = *hudPoolCount;
    draw(task);
    taskNote((void *)draw, before);
}

static int taskSide(const TaskDraw *task, uint8_t *base);

typedef void (*MultiDrawFn)(void *manager);
static MultiDrawFn multiDrawOri;

static void multiDrawWide(void *manager)
{
    int before = *hudPoolCount;
    multiDrawOri(manager);
    taskNote((void *)multiDrawOri, before);
    if (hudRace)
    {
        uint8_t *base = *hudPoolBase;
        for (int i = 0; i < taskDrawCount; i++)
        {
            int side = taskSide(&taskDraws[i], base);
            for (int h = taskDraws[i].before; h < taskDraws[i].after; h++)
                if (!hudFullScreen(base + h * 0x68, (float *)(base + h * 0x68 + 0x10)))
                    hudMove((float *)(base + h * 0x68 + 0x10), side);
        }
    }
    taskDrawCount = 0;
    hudRace = false;
}

// The side of a task's sprites in the race: the order of the cars (COrderInfo) and the credits (CCreditDispTask) at
// the left; the animations (klCSprAnimation: the boost's gauge, its flame and its button...) by where they are, the
// bottom right's cluster and the right third to the right, the left third to the left, the middle's (the count down,
// the messages) left there
static void *orderDraw, *creditDraw, *animationDraw;

static int taskSide(const TaskDraw *task, uint8_t *base)
{
    if (task->draw == orderDraw || task->draw == creditDraw)
        return HUD_LEFT;
    if (task->draw != animationDraw || task->after <= task->before)
        return HUD_NONE;
    float x = 0.0f, y = 0.0f;
    for (int h = task->before; h < task->after; h++)
    {
        const float *matrix = (const float *)(base + h * 0x68 + 0x10);
        x += matrix[12];
        y += matrix[13];
    }
    x /= (float)(task->after - task->before);
    y /= (float)(task->after - task->before);
    if (x > 440.0f || (y > 340.0f && x > 250.0f))
        return HUD_RIGHT;
    if (x < 200.0f)
        return HUD_LEFT;
    return HUD_NONE;
}

// The light screen fading out as the count down begins (CRaceSceneObj::CtrlCountDownCamera: a klCSprRect, its
// klCSprRectParam on the stack: the pivot, the width at +0x50, the height, the scale, the position at +0x60): 640 wide
// at 0, the frame's width from its left edge instead
static void countDownInstall(void)
{
    uint8_t *code = (uint8_t *)findStaticFnAddr("_ZN13CRaceSceneObj19CtrlCountDownCameraEv");
    static const uint8_t width[] = {0xc7, 0x44, 0x24, 0x50, 0x00, 0x00, 0x20, 0x44}; // mov [esp + 0x50], 640.0f
    static const uint8_t left[] = {0xc7, 0x44, 0x24, 0x60, 0x00, 0x00, 0x00, 0x00};  // mov [esp + 0x60], 0.0f
    if (!code || memcmp(code + 0x179, width, sizeof(width)) || memcmp(code + 0x15e, left, sizeof(left)))
    {
        log_warn("Race TV wide screen: the count down's screen not as expected, left at 4:3");
        return;
    }
    float screenWidth = 640.0f * wideScale, screenLeft = -hudShift;
    uint32_t value;
    memcpy(&value, &screenWidth, sizeof(value));
    setVariable((size_t)(code + 0x179 + 4), value);
    memcpy(&value, &screenLeft, sizeof(value));
    setVariable((size_t)(code + 0x15e + 4), value);
}

static void taskInstall(void)
{
    uint8_t *process = (uint8_t *)findStaticFnAddr("_ZN20klCKernelProcessProc7ProcessEP17klCProcessManager");
    uint8_t *call = process ? process + 0xd0 : NULL;
    uint8_t *multi = process ? process + 0xe9 : NULL;
    if (!call || call[0] != 0x53 || call[1] != 0x8b || call[2] != 0x03 || call[3] != 0xff || call[4] != 0x50 ||
        call[5] != 0x1c || multi[0] != 0xe8)
    {
        log_warn("Race TV wide screen: the tasks' draws not as expected, their HUD left in the middle");
        return;
    }
    orderDraw = findStaticFnAddr("_ZN10COrderInfo4DrawEv");
    creditDraw = findStaticFnAddr("_ZN15CCreditDispTask4DrawEv");
    animationDraw = findStaticFnAddr("_ZN4klib15klCSprAnimation4DrawEv");
    spritePrim = findStaticFnAddr("_ZN4klib16klDrawPrimTriTexEPNS_17klCDrawPrimHeaderE");
    rectPrim = findStaticFnAddr("_ZN4klib13klDrawPrimTriEPNS_17klCDrawPrimHeaderE");
    multiDrawOri = (MultiDrawFn)(multi + 5 + *(int32_t *)(multi + 1));
    patchMemoryFromString((size_t)(call + 5), "90");
    replaceCallAtAddress((size_t)(call + 1), (void *)taskDraw);
    replaceCallAtAddress((size_t)multi, (void *)multiDrawWide);
}

// --- the black bars
// Anything but the race (its HUD drawn: the menus, the championship's panels before the race's scene, the movies, the
// transitions) is the game's 4:3 picture in the frame's middle, its background or the 3D scene showing at the sides,
// its panels sliding through them: covered at the frame's end with black bars, the 4:3 picture left unstretched
static bool barsOn;

void srtvWideFrameEnd(void)
{
    if (!barsOn)
        return;
    bool race = raceFrame;
    raceFrame = false;
    if (race)
        return;
    int width = renderScaleActive() ? renderWidth : gWidth;
    int height = renderScaleActive() ? renderHeight : gHeight;
    int margin = (int)lroundf((float)width * (1.0f - 1.0f / wideScale) / 2.0f);
    if (margin <= 0 || width <= 0 || height <= 0)
        return;
    GLboolean scissor = glad_glIsEnabled(GL_SCISSOR_TEST);
    GLint box[4];
    GLfloat clear[4];
    GLboolean mask[4];
    glad_glGetIntegerv(GL_SCISSOR_BOX, box);
    glad_glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
    glad_glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    glad_glEnable(GL_SCISSOR_TEST);
    glad_glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glad_glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glad_glScissor(0, 0, margin, height);
    glad_glClear(GL_COLOR_BUFFER_BIT);
    glad_glScissor(width - margin, 0, margin, height);
    glad_glClear(GL_COLOR_BUFFER_BIT);
    glad_glClearColor(clear[0], clear[1], clear[2], clear[3]);
    glad_glColorMask(mask[0], mask[1], mask[2], mask[3]);
    glad_glScissor(box[0], box[1], box[2], box[3]);
    if (!scissor)
        glad_glDisable(GL_SCISSOR_TEST);
}

// The aspect ratio 16:9 or 21:9 (as Cruis'n Blast's 21:9), with an internal resolution wider than 4:3
int srtvWideActive(void)
{
    int aspect = getConfig()->aspectRatio;
    return (aspect == ASPECT_16_9 || aspect == ASPECT_ULTRA_WIDE) && (float)gWidth / (float)gHeight > 1.01f * 4.0f / 3.0f;
}

void srtvWidescreen(void)
{
    if (!srtvWideActive())
        return;
    wideAspect = (float)gWidth / (float)gHeight;
    wideScale = wideAspect / (4.0f / 3.0f);

    void *perspective = findStaticFnAddr("nnMakePerspectiveMatrix");
    void *ortho = findStaticFnAddr("nnMakeOrthoMatrix");
    // The 2D's projections: klCEnv::SetUpDevice2D's and klib::klBeginPrimitive2D's calls to nnMakeOrthoMatrix
    void *setUp2D = findStaticFnAddr("_ZN6klCEnv13SetUpDevice2DERK9klCScreen");
    void *begin2D = findStaticFnAddr("_ZN4klib18klBeginPrimitive2DEff");
    uint8_t *orthoCalls[2] = {setUp2D ? (uint8_t *)setUp2D + 0x416 : NULL, begin2D ? (uint8_t *)begin2D + 0x2ee : NULL};
    for (int i = 0; i < 2; i++)
        if (!orthoCalls[i] || orthoCalls[i][0] != 0xe8 ||
            orthoCalls[i] + 5 + *(int32_t *)(orthoCalls[i] + 1) != (uint8_t *)ortho)
            orthoCalls[i] = NULL;
    if (!perspective || !ortho || !orthoCalls[0] || !orthoCalls[1])
    {
        log_warn("Race TV wide screen: the game not as expected, left at 4:3");
        return;
    }
    perspectiveOri = (PerspectiveFn)trampolineHook(perspective, (void *)perspectiveWide, 7);
    orthoOri = (OrthoFn)ortho;
    for (int i = 0; i < 2; i++)
        replaceCallAtAddress((size_t)orthoCalls[i], (void *)ortho2DWide);
    hudShift = 320.0f * (wideScale - 1.0f);
    hudInstall();
    countDownInstall();
    barsOn = true;
    if (hudPoolCount)
        taskInstall();
    log_info("Race TV wide screen: %d x %d, 3D at %.3f:1, 2D in the middle", gWidth, gHeight, wideAspect);
}
