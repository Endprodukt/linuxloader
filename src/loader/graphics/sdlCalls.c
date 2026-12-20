#ifndef __i386__
#define __i386__
#endif
#undef __x86_64__
#define GL_GLEXT_PROTOTYPES
#include <glad/gl.h>

#ifdef __linux__
#include <X11/Xlib.h>
#include <GL/glx.h>
#endif

#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_image/SDL_image.h>
#include <stdbool.h>
#include <unistd.h>

#include "blitStretching.h"
#include "../config/config.h"
#include "crossHair.h"
#include "overlayMsgs.h"
#include "fpsLimiter.h"
#include "../agent/agent.h"
#include "customCursor.h"
#include "../input/sdlInput.h"
#include "../hardware/lindbergh/jvs.h"
#include "../hardware/lindbergh/forceFeedback.h"
#include "../hardware/lindbergh/realCard.h"
#ifdef _WIN32
#include <windows.h>
#include "../gui/gui.h"
#endif
#include "../resources/LiberationMono-Regular.h"
#include "../resources/icon.h"
#include "../log/log.h"
#include "sdlCalls.h"
#include "../input/wiimoteEvdev.h"

extern uint32_t gId;
extern int gGrp;
extern int gWidth;
extern int gHeight;

#ifdef __linux__
Display *x11Display = NULL;
Window x11Window;
#endif

extern SDL_Cursor *customCursor;
extern SDL_Cursor *touchCursor;

bool creatingWindow = false;
SDL_Window *g_SdlWindow = NULL;
SDL_GLContext g_SdlContext = NULL;
bool sdlInputInitialized = false;

int glutInitialized = 0;

bool isFullScreen = false;
bool sdlFontInit = false;

static void sdlFullscreenMode(void);
SDL_Renderer *fontRenderer;
TTF_Font *font;

void GLAPIENTRY openglDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar *message,
                                    const void *userParam)
{
    if (id == 1099)
        return;
    // A driver's warning can come at every draw call (NVIDIA's 131222 thousands of times a second, halving the frame
    // rate when each is written to the log): the first few of each id only, errors always
    enum { SHOWN_PER_ID = 5, MAX_IDS = 256 };
    static struct { GLuint id; int count; } shown[MAX_IDS];
    static int ids = 0;
    if (severity != GL_DEBUG_SEVERITY_HIGH)
    {
        int i = 0;
        while (i < ids && shown[i].id != id)
            i++;
        if (i == MAX_IDS)
            return;
        if (i == ids)
            shown[ids++].id = id;
        if (shown[i].count >= SHOWN_PER_ID)
            return;
        if (++shown[i].count == SHOWN_PER_ID)
            printf("OpenGL Debug Message: the next ones of ID %u are not shown\n", id);
    }
    printf("OpenGL Debug Message:\n");
    printf("Source: 0x%x\n", source);
    printf("Type: 0x%x\n", type);
    printf("ID: %u\n", id);
    printf("Severity: 0x%x\n", severity);
    printf("Message: %s\n", message);

    if (severity == GL_DEBUG_SEVERITY_HIGH)
    {
        printf("This is a high severity error!\n");
    }
}

int initSDL()
{
    // Keep reading joysticks when the window is not focused (cabinet frontends, feeders such as vJoy)
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC | SDL_INIT_GAMEPAD))
    {
        log_error("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }

    if (gGrp == GROUP_OUTRUN_TEST || gGrp == GROUP_ID_SERVERBOX)
    {
        if (!TTF_Init())
        {
            log_error("SDL_ttf could not initialize! SDL_ttf Error: %s\n", SDL_GetError());
            return 1;
        }
        SDL_IOStream *rw = SDL_IOFromConstMem(LiberationMonoRegular_ttf, LiberationMonoRegular_ttf_length);
        float fontSize = 16.0;
        if (gWidth > 640)
            fontSize = fontSize * (((float)gWidth / 640.0f) + ((float)gHeight / 480.0f)) / 2.0f;

        font = TTF_OpenFontIO(rw, 1, fontSize);
        fontRenderer = SDL_CreateRenderer(g_SdlWindow, "");
    }
    return 0;
}

#ifdef _WIN32
// Windows gives the foreground only to the program the user last used, the front end or the picker: the game, started
// by the process that runs the game and its test menu in turn, would open without the keyboard, and Escape (ExitGame)
// would not reach it. The window takes it, attached to the foreground window's input, as the picker does when the game
// ends
static HWND windowHandle(SDL_Window *window)
{
    return (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
}

static bool hasForeground(SDL_Window *window)
{
    HWND hwnd = windowHandle(window);
    return hwnd && GetForegroundWindow() == hwnd;
}

static void takeForeground(SDL_Window *window)
{
    HWND hwnd = windowHandle(window);
    if (!hwnd)
        return;
    DWORD foregroundThread = GetWindowThreadProcessId(GetForegroundWindow(), NULL);
    DWORD thisThread = GetCurrentThreadId();
    AttachThreadInput(foregroundThread, thisThread, TRUE);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);
    AttachThreadInput(foregroundThread, thisThread, FALSE);
}
#endif

SDL_DisplayID getTargetDisplayID()
{
    int numDisplays = 0;
    SDL_DisplayID *sdlDisplayId = SDL_GetDisplays(&numDisplays);
    if (!sdlDisplayId || numDisplays < 1)
    {
        SDL_free(sdlDisplayId);
        return SDL_GetPrimaryDisplay();
    }

    int index = getConfig()->displayIndex;
    if (index < 0 || index >= numDisplays)
    {
        log_warn("DISPLAY_INDEX %d is out of range (%d display(s) detected), will use the first one.\n", index, numDisplays);
        index = 0;
    }

    SDL_DisplayID displayId = sdlDisplayId[index];
    SDL_free(sdlDisplayId);
    return displayId;
}

void startSDL()
{
    creatingWindow = true;
    SDL_DisplayID targetDisplay = getTargetDisplayID();

    const SDL_DisplayMode *displayMode = SDL_GetCurrentDisplayMode(targetDisplay);
    if (displayMode == NULL)
    {
        log_error("SDL_GetCurrentDisplayMode Error: %s\n", SDL_GetError());
        SDL_Quit();
        exit(EXIT_FAILURE);
    }

    if (getConfig()->showDebugMessages)
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); // Double buffering
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);  // 24-bit depth buffer
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);   // Set the alpha size to 8 bits
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BUFFER_SIZE, 32);
    SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 1);

    if (gGrp == GROUP_ABC || gGrp == GROUP_VF5 || gId == R_TUNED_SBQW || gId == GHOST_SQUAD_EVOLUTION_SBNJ || gId == SEGA_RACE_TV_SBPF ||
        gId == MJ4_SBPN_REVG || gId == MJ4_EVO_SBTA)
    {
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 1);
    }

    int windowWidth = gWidth;
    if (gGrp == GROUP_OUTRUN && getConfig()->width == 640)
    {
        gameIsOutrunChihiroMode = 1;
        gWidth = 800;
    }

    uint32_t windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN;

    char title[256];
    formatWindowTitle(title, sizeof(title), -1.0);
    g_SdlWindow = SDL_CreateWindow(title, windowWidth, gHeight, windowFlags);

    if (g_SdlWindow)
    {
        SDL_IOStream *io = SDL_IOFromConstMem(icon256x256, sizeof(icon256x256));
        if (io)
        {
            SDL_Surface *iconSurface = IMG_Load_IO(io, true);
            if (iconSurface)
            {
                SDL_SetWindowIcon(g_SdlWindow, iconSurface);
                SDL_DestroySurface(iconSurface);
            }
        }
    }

    // Hacky way to make AxA games render the characters properly
    if (gId == QUIZ_AXA_SBMS || gId == QUIZ_AXA_SBUR_LIVE)
        SDL_SetWindowSize(g_SdlWindow, 1024, 768);

    if (!g_SdlWindow)
    {
        SDL_Quit();
        log_error("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        exit(EXIT_FAILURE);
    }

    if (gId == GHOST_SQUAD_EVOLUTION_SBNJ || gId == MJ4_EVO_SBTA || gId == MJ4_SBPN_REVG)
        SDL_SetWindowSize(g_SdlWindow, gWidth, gHeight + 1);

    // Place the window on the selected display, fullscreen is then applied on that display
    SDL_SetWindowPosition(g_SdlWindow, SDL_WINDOWPOS_CENTERED_DISPLAY(targetDisplay), SDL_WINDOWPOS_CENTERED_DISPLAY(targetDisplay));

#ifdef __linux__
    x11Display = (Display *)SDL_GetPointerProperty(SDL_GetWindowProperties(g_SdlWindow), SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
    x11Window = (Window)SDL_GetNumberProperty(SDL_GetWindowProperties(g_SdlWindow), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    if (!x11Display || !x11Window)
    {
        log_error("This program is not running on X11 or failed to get window/display.\n");
    }
#endif

    g_SdlContext = SDL_GL_CreateContext(g_SdlWindow);
    if (!g_SdlContext)
    {
        SDL_DestroyWindow(g_SdlWindow);
        SDL_Quit();
        log_error("OpenGL context could not be created! SDL_Error: %s\n", SDL_GetError());
        exit(EXIT_FAILURE);
    }
    applyVsync(g_SdlContext);

    // With the FPS limiter on it is the only frame clock; driver vsync on top of it would drift
    // against it and drop frames. The VSYNC option, when set, takes precedence over this.
    if (getConfig()->fpsLimiter && getConfig()->vsync == 0)
        SDL_GL_SetSwapInterval(0);

    if (getConfig()->showDebugMessages)
    {
        // Enable OpenGL debug output
        glad_glEnable(GL_DEBUG_OUTPUT);
        glad_glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glad_glDebugMessageCallback(openglDebugCallback, NULL);
    }

#ifdef _WIN32
    // A window smaller than the render resolution is drawn offscreen and scaled down (blitStretching.c): it can be
    // made as small as 320x240, 512x384 for a 1024x768 game.
    SDL_SetWindowMinimumSize(g_SdlWindow, windowWidth < 320 ? windowWidth : 320, gHeight < 240 ? gHeight : 240);
#else
    SDL_SetWindowMinimumSize(g_SdlWindow, windowWidth, gHeight);
#endif

    // Hacky way to make AxA games render the characters properly
    if (gId == QUIZ_AXA_SBMS || gId == QUIZ_AXA_SBUR_LIVE)
        SDL_SetWindowPosition(g_SdlWindow, SDL_WINDOWPOS_CENTERED_DISPLAY(targetDisplay), SDL_WINDOWPOS_CENTERED_DISPLAY(targetDisplay));

    if (!getConfig()->fullscreen && !gameIsOutrunChihiroMode)
    {
        int aspectW, aspectH;
        blitWindowedSize(windowWidth, gHeight, &aspectW, &aspectH);
        if (aspectW != windowWidth || aspectH != gHeight)
            SDL_SetWindowSize(g_SdlWindow, aspectW, aspectH);
    }

    if (getConfig()->fullscreen)
    {
        sdlFullscreenMode();
        SDL_SetWindowFullscreen(g_SdlWindow, true);
        isFullScreen = true;
    }

    initBlitting();
#ifdef _WIN32
    guiOverlayInit(g_SdlWindow);
#endif

    SDL_SetWindowResizable(g_SdlWindow, true);

    if (!agentHidden()) // --agent: the game draws offscreen, its window never shown
        SDL_ShowWindow(g_SdlWindow);

    Uint64 startTime = SDL_GetTicks();
    int running = 1;
#ifdef _WIN32
    // Taken again during this second if another window gets it back (the console the game was started from)
    int foregroundTries = 0;
#endif

    while (running)
    {
        if (SDL_GetTicks() - startTime >= 1000)
            running = 0;
#ifdef _WIN32
        if (!agentHidden() && !hasForeground(g_SdlWindow))
        {
            foregroundTries++;
            takeForeground(g_SdlWindow);
        }
#endif
        glad_glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glad_glClear(GL_COLOR_BUFFER_BIT);
        SDL_GL_SwapWindow(g_SdlWindow);
        SDL_PumpEvents();
    }
#ifdef _WIN32
    if (!agentHidden() && foregroundTries)
    {
        if (hasForeground(g_SdlWindow))
            log_info("Game window: in the foreground, taken %d time(s)", foregroundTries);
        else
            log_warn("Game window: Windows refused it the foreground (%d tries); click it to give it the keyboard",
                     foregroundTries);
    }
#endif

    creatingWindow = false;

    printf("  RESOLUTION: %dx%d\n", gWidth, gHeight);

    loadCursors();
    if (customCursor)
        setCursor(customCursor);

    if (getConfig()->enableCrosshairs &&
        (gGrp == GROUP_HOD4 || gGrp == GROUP_HOD4_TEST || gGrp == GROUP_HOD4_SP || gGrp == GROUP_HOD4_SP_TEST || gGrp == GROUP_RAMBO ||
         gId == GHOST_SQUAD_EVOLUTION_SBNJ || gId == PRIMEVAL_HUNT_SBPP))
        initCrossHairs();

    if ((gId == MJ4_SBPN_REVG || gId == MJ4_EVO_SBTA || gId == QUIZ_AXA_SBMS || gId == QUIZ_AXA_SBUR_LIVE) &&
        strcmp(getConfig()->touchCursor, "") != 0 && getConfig()->emulateTouchscreen)
        setCursor(touchCursor);
    else if (getConfig()->hideCursor)
        SDL_HideCursor();
}

/*
 * Fix for Let's Go Jungle window resize
 */
void refreshResizedDrawable()
{
    if (gGrp != GROUP_LGJ)
        return;

    static int lastWidth = 0;
    static int lastHeight = 0;
    static int pendingClears = 0;

    if (g_SdlWindow == NULL)
        return;

    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(g_SdlWindow, &width, &height);
    if (width <= 0 || height <= 0)
        return;

    if (width != lastWidth || height != lastHeight)
    {
        lastWidth = width;
        lastHeight = height;
        /* The buffers are reallocated lazily, so clear across the swap too. */
        pendingClears = 2;
    }

    if (pendingClears == 0)
        return;

    pendingClears--;

    GLint drawFbo = 0;
    GLboolean depthMask = GL_TRUE;
    GLint stencilMask = 0;
    GLfloat clearDepth = 1.0f;
    GLint clearStencil = 0;
    GLboolean scissor = glad_glIsEnabled(GL_SCISSOR_TEST);

    glad_glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
    glad_glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
    glad_glGetIntegerv(GL_STENCIL_WRITEMASK, &stencilMask);
    glad_glGetFloatv(GL_DEPTH_CLEAR_VALUE, &clearDepth);
    glad_glGetIntegerv(GL_STENCIL_CLEAR_VALUE, &clearStencil);

    glad_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    if (scissor)
        glad_glDisable(GL_SCISSOR_TEST);
    glad_glDepthMask(GL_TRUE);
    glad_glStencilMask(0xFFFFFFFFu);
    glad_glClearDepth(1.0);
    glad_glClearStencil(0);
    glad_glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    glad_glClearStencil(clearStencil);
    glad_glClearDepth((GLdouble)clearDepth);
    glad_glStencilMask((GLuint)stencilMask);
    glad_glDepthMask(depthMask);
    if (scissor)
        glad_glEnable(GL_SCISSOR_TEST);
    glad_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, drawFbo);
}

SDL_Window *getSDLWindow()
{
    return g_SdlWindow;
}

SDL_GLContext getSDLContext()
{
    return g_SdlContext;
}

int makeSDLCurrent(SDL_Window *win, SDL_GLContext ctx)
{
    return SDL_GL_MakeCurrent(win, ctx);
}

/* Sets the VSYNC option of the config on the current context (again each time another one becomes current).
   Does nothing when VSYNC is false, so the driver keeps deciding as before. */
void applyVsync(SDL_GLContext ctx)
{
    static SDL_GLContext lastCtx = NULL;
    int vsync = getConfig()->vsync;

    if (vsync == 0 || ctx == NULL || ctx == lastCtx)
        return;
    lastCtx = ctx;

    if (vsync < 0 && !SDL_GL_SetSwapInterval(-1))
    {
        log_warn("Adaptive VSync not supported (%s), using normal VSync", SDL_GetError());
        vsync = 1;
    }
    if (vsync > 0 && !SDL_GL_SetSwapInterval(1))
    {
        log_warn("Could not enable VSync: %s", SDL_GetError());
        return;
    }
    log_info("VSync %s on GL context %p", vsync < 0 ? "adaptive" : "on", ctx);
}

void sdlQuit()
{
    ffbStopAtExit(); // Escape or the window closed: the wheel let go before anything else
    setSwitch(SYSTEM, BUTTON_TEST, 1);
    usleep(50000);
    setSwitch(SYSTEM, BUTTON_TEST, 0);
    usleep(50000);

    if (TTF_WasInit())
    {
        if (font)
        {
            TTF_CloseFont(font);
            font = NULL;
        }
        TTF_Quit();
    }
    if (fontRenderer)
    {
        SDL_DestroyRenderer(fontRenderer);
        fontRenderer = NULL;
    }

    if (g_SdlContext)
    {
        SDL_GL_DestroyContext(g_SdlContext);
        g_SdlContext = NULL;
    }

    if (g_SdlWindow)
    {
        SDL_DestroyWindow(g_SdlWindow);
        g_SdlWindow = NULL;
    }
    SDL_Quit();
    exit(0);
}

// The full screen of DISPLAY_MODE: FULLSCREEN and FULLSCREEN_STRETCH set the screen to the game's resolution (the
// closest mode the screen has; none: as BORDERLESS), BORDERLESS and BORDERLESS_STRETCH keep the desktop's, the window
// borderless over it (also when only FULLSCREEN = true was given)
static void sdlFullscreenMode(void)
{
    int mode = getConfig()->displayMode;
    if (mode == DISPLAY_FULLSCREEN || mode == DISPLAY_FULLSCREEN_STRETCH)
    {
        // The screen at the internal resolution chosen (WIDTH x HEIGHT), whatever size the game draws at: a game that
        // keeps its own size is fitted to it (blitPresent). With AUTO the size the game draws at (gWidth x gHeight):
        // config->width/height is then the game table's native size, not always the one it draws at (Let's Go Jungle
        // and Primeval Hunt draw at the desktop's size in full screen, patchResolution.c)
        const int chosen = getConfig()->internalWidth > 0 || getConfig()->internalHeight > 0;
        int width = chosen && getConfig()->width > 0 ? getConfig()->width : gWidth;
        int height = chosen && getConfig()->height > 0 ? getConfig()->height : gHeight;
        SDL_DisplayMode closest;
        if (SDL_GetClosestFullscreenDisplayMode(SDL_GetDisplayForWindow(g_SdlWindow), width, height, 0.0f, false,
                                                &closest) &&
            SDL_SetWindowFullscreenMode(g_SdlWindow, &closest))
        {
            log_info("Full screen at %dx%d, %.2f Hz", closest.w, closest.h, closest.refresh_rate);
            return;
        }
        log_warn("No screen mode for %dx%d (%s): borderless full screen at the desktop's resolution", width, height,
                 SDL_GetError());
    }
    SDL_SetWindowFullscreenMode(g_SdlWindow, NULL);
}

// ASPECT_RATIO and DISPLAY_MODE changed while the game runs (Tab settings): the picture follows them at the next
// frame, the window here.
void sdlApplyDisplaySettings(void)
{
    if (!g_SdlWindow || gameIsOutrunChihiroMode)
        return;
    bool fullscreen = getConfig()->fullscreen != 0;
    if (fullscreen)
        sdlFullscreenMode(); // the screen's mode follows FULLSCREEN and BORDERLESS, also while in full screen
    if (fullscreen != isFullScreen && SDL_SetWindowFullscreen(g_SdlWindow, fullscreen))
        isFullScreen = fullscreen;
    if (!isFullScreen)
    {
        int gameW, gameH, windowW, windowH;
        blitGameWindowSize(&gameW, &gameH);
        blitWindowedSize(gameW, gameH, &windowW, &windowH);
        SDL_SetWindowSize(g_SdlWindow, windowW, windowH);
    }
}

#ifdef _WIN32
// Escape on a game that froze: its keys are read when it draws a picture (pollEvents), so a game waiting for ever for
// something would keep the screen. This thread reads the key itself once no events were read for FROZEN_MS, and ends the
// program at once: the frozen thread holds the window and the OpenGL context, which cannot be closed from here.
// Only Escape, as long as controls.ini gives it to ExitGame
#define FROZEN_MS 3000

static SDL_AtomicInt lastPoll; // GetTickCount, at the last pollEvents

// The keyboard is the game's: its window, or the one Windows puts in its place once it no longer answers
static bool frozenGameHasForeground(HWND game)
{
    typedef HWND(WINAPI * HungWindowFromGhostWindowFn)(HWND);
    HWND front = GetForegroundWindow();
    if (!front || front == game)
        return front != NULL;
    HungWindowFromGhostWindowFn hungWindow =
        (HungWindowFromGhostWindowFn)(void *)GetProcAddress(GetModuleHandleA("user32.dll"), "HungWindowFromGhostWindow");
    return hungWindow && hungWindow(front) == game;
}

static DWORD WINAPI stopWheel(LPVOID unused)
{
    (void)unused;
    ffbStopAtExit();
    return 0;
}

static DWORD WINAPI frozenWatch(LPVOID window)
{
    for (;;)
    {
        Sleep(50);
        DWORD silent = GetTickCount() - (DWORD)SDL_GetAtomicInt(&lastPoll);
        if (silent < FROZEN_MS || !(GetAsyncKeyState(VK_ESCAPE) & 0x8000) || !frozenGameHasForeground((HWND)window))
            continue;
        log_warn("Escape: the game has drawn nothing for %lu s, the program is ended", silent / 1000);
        // The wheel let go first, on its own thread: the frozen game may hold what it needs
        HANDLE wheel = CreateThread(NULL, 0, stopWheel, NULL, 0, NULL);
        if (wheel)
            WaitForSingleObject(wheel, 1500);
        Sleep(100); // the log's last lines
        TerminateProcess(GetCurrentProcess(), 0);
    }
    return 0;
}

static void frozenWatchPoll(void)
{
    static bool started = false;
    SDL_SetAtomicInt(&lastPoll, (int)GetTickCount());
    if (started || !g_SdlWindow || !sdlInputInitialized)
        return;
    started = true;
    // The agent's game waits between its steps, and reads no keyboard
    if (agentActive() || !keyExitsGame(SDL_SCANCODE_ESCAPE))
        return;
    HANDLE thread = CreateThread(NULL, 0, frozenWatch, windowHandle(g_SdlWindow), 0, NULL);
    if (thread)
        CloseHandle(thread);
}
#endif

void pollEvents()
{
#ifdef _WIN32
    frozenWatchPoll();
#endif
    sdlFfbGameAlive();
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        // The agent mode: the inputs are the agent's holds; keyboard, mouse and controllers are not read
        if (agentBlocksInputs() && event.type >= SDL_EVENT_KEY_DOWN && event.type < SDL_EVENT_FINGER_DOWN)
            continue;
#ifdef _WIN32
        if (guiOverlayProcessEvent(&event))
            continue;
#endif
#ifdef __linux__
        if (event.type == SDL_WIIMOTION_EVENT)
            processSdlEvent(&event);
#endif
        switch (event.type)
        {
            case SDL_EVENT_KEY_DOWN:
            {
                SDL_Keymod mod = SDL_GetModState();
                if ((event.key.key == SDLK_RETURN && (mod & SDL_KMOD_ALT)) || event.key.key == SDLK_F11)
                {
                    if (isFullScreen)
                    {
                        if (!SDL_SetWindowFullscreen(g_SdlWindow, 0))
                        {
                            log_error("Error setting windowed mode: %s\n", SDL_GetError());
                        }
                        else
                        {
                            int gameW, gameH, windowW, windowH;
                            blitGameWindowSize(&gameW, &gameH);
                            blitWindowedSize(gameW, gameH, &windowW, &windowH);
                            if (windowW != gameW || windowH != gameH)
                                SDL_SetWindowSize(g_SdlWindow, windowW, windowH);
                            else if ((long long)gameW * 3 == (long long)gameH * 4)
                                SDL_SetWindowSize(g_SdlWindow, gameW + 1, gameH);
                            else
                                SDL_SetWindowSize(g_SdlWindow, gameW, gameH + 1);
                            isFullScreen = false;
                            if (getConfig()->fullscreen)
                                SDL_SetWindowBordered(g_SdlWindow, true);
                        }
                    }
                    else
                    {
                        sdlFullscreenMode();
                        if (!SDL_SetWindowFullscreen(g_SdlWindow, true))
                        {
                            log_error("Error setting fullscreen mode: %s\n", SDL_GetError());
                        }
                        else
                        {
                            isFullScreen = true;
                        }
                    }
                    break;
                }
                if (event.key.key == SDLK_F12)
                {
                    fpsOverlayToggleVisibility();
                    return;
                }
            }
            case SDL_EVENT_KEY_UP:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
            case SDL_EVENT_JOYSTICK_BUTTON_UP:
            case SDL_EVENT_JOYSTICK_AXIS_MOTION:
            case SDL_EVENT_JOYSTICK_HAT_MOTION:
            case SDL_EVENT_JOYSTICK_ADDED:
            case SDL_EVENT_JOYSTICK_REMOVED:
                processSdlEvent(&event);
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                sdlQuit();
                break;
            case SDL_EVENT_WINDOW_RESTORED:
            {
                int gameW, gameH, windowW, windowH;
                blitGameWindowSize(&gameW, &gameH);
                blitWindowedSize(gameW, gameH, &windowW, &windowH);
                if (windowW != gameW || windowH != gameH)
                    SDL_SetWindowSize(g_SdlWindow, windowW, windowH);
                else if (((long long)gameW * 3 == (long long)gameH * 4) || gGrp == GROUP_HUMMER)
                    SDL_SetWindowSize(g_SdlWindow, gameW + 1, gameH);
                else
                    SDL_SetWindowSize(g_SdlWindow, gameW, gameH + 1);
            }
            break;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
                processSdlEvent(&event);
            default:
                break;
        }
    }
    if (sdlInputInitialized)
    {
        if (gGrp == GROUP_HOD4 || gGrp == GROUP_HOD4_TEST)
            updateGunShake();
        if (!agentBlocksInputs()) // built from the controllers' axes, which would undo the agent's holds
            updateCombinedAxes();
        realCardPoll(); // a real card held to the PC's reader: inserted as the card key does
        processChangedActions();
    }
}
