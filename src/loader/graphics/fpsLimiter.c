#include <sys/time.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <SDL3/SDL.h>

#include "../config/config.h"
#include "../graphics/fpsLimiter.h"
#include "../graphics/overlayMsgs.h"
#include "../log/log.h"
#include "sdlCalls.h"

FpsLimit fpsLimit;
double lastTime = 0.0;
int frameCount = 0;
double fps = 0.0;

static int gFpsSlot = -1;
static int gFpsPosition = 0;
static bool gFpsVisible = false;

void initFpsLimiter()
{
    /* Read overlay config: position from config, visibility from config */
    gFpsPosition = getConfig()->fpsOverlayPosition;
    if (gFpsPosition < 0) gFpsPosition = 0;
    if (gFpsPosition > 3) gFpsPosition = 3;

    gFpsVisible = (getConfig()->fpsOverlayEnabled != 0);

    if (getConfig()->fpsLimiter == 1)
    {
        fpsLimit.targetFrameTime = 1000000 / getConfig()->fpsTarget;
        fpsLimit.frameEnd = clockNow();
    }
}

double getTimeInMilliseconds()
{
    struct timeval time;
    gettimeofday(&time, NULL);
    return (time.tv_sec * 1000.0) + (time.tv_usec / 1000.0);
}

double getTimeInSeconds()
{
    struct timeval time;
    gettimeofday(&time, NULL);
    return (double)time.tv_sec + (double)time.tv_usec / 1000000.0;
}

double calculateFps()
{
    double currentTime = getTimeInSeconds();
    double deltaTime = currentTime - lastTime;
    frameCount++;
    if (deltaTime >= 1.0)
    {
        fps = frameCount / deltaTime;
        frameCount = 0;
        lastTime = currentTime;
    }
    return fps;
}

long clockNow()
{
    struct timeval time_now;
    gettimeofday(&time_now, NULL);
    return time_now.tv_sec * 1000000L + time_now.tv_usec;
}

// The refresh rate of the screen the game is on (DISPLAY_INDEX), the primary one without a window; 0 when unknown
static float screenRefreshRate(void)
{
    SDL_Window *window = getSDLWindow();
    SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : 0;
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(display ? display : SDL_GetPrimaryDisplay());
    return mode ? mode->refresh_rate : 0.0f;
}

// With VSYNC on (also switched in game) the limiter stays, at FPS_TARGET itself:
// - while the swap does not wait (VSync not yet in effect at the start, refused or forced off by the driver, a hidden
//   window) it keeps the game at its speed;
// - while it does, the limiter takes most of the frame asleep and the swap has little left to wait. OutRun 2 needs
//   this: with the game's thread waiting in the swap for the screen its sprites stop loading at the start (System_Ctrl
//   step 3, a black screen). Measured on Windows/NVIDIA at 59.97 Hz: limiter skipped or set 5 % shorter (63 fps) hung
//   at every start, at FPS_TARGET none did; 59.96-59.99 fps, no drift, its sleep being measured from the last swap.
// At another rate (60 on a 144 Hz screen) a frame lands on every third refresh, about 48 fps: a warning, once.
static void vsyncRateWarning(void)
{
    static bool warned = false;
    if (warned || getConfig()->vsync == 0)
        return;
    warned = true;
    float rate = screenRefreshRate();
    if (rate > 0.0f && fabsf(rate - getConfig()->fpsTarget) > 1.0f)
        log_warn("VSync on with the frame rate limit at %.2f on a %.2f Hz screen: the game may run slower than its "
                 "speed. Set FPS_TARGET to the screen's rate, or turn FPS_LIMITER_ENABLED off.",
                 getConfig()->fpsTarget, rate);
}

void frameTiming()
{
    vsyncRateWarning();
    fpsLimit.frameStart = clockNow();
    fpsLimiter(&fpsLimit);
    fpsLimit.frameEnd = clockNow();
}

void fpsLimiter(FpsLimit *stats)
{
    stats->sleepTime = stats->targetFrameTime - (stats->frameStart - stats->frameEnd);

    if (stats->sleepTime > stats->frameOverhead)
    {
        long adjustedSleep = stats->sleepTime - stats->frameOverhead;

        usleep(adjustedSleep);

        stats->frameOverhead = (clockNow() - stats->frameStart) - adjustedSleep;

        if (stats->frameOverhead > stats->targetFrameTime / 2)
        {
            stats->frameOverhead = 0;
        }
    }
}

void fpsOverlayUpdateFps(double fps)
{
    char fpsStr[64];
    snprintf(fpsStr, sizeof(fpsStr), "FPS: %.2f", fps);

    if (gFpsSlot < 0)
    {
        int pos = gFpsPosition;
        if (pos < 0) pos = 0;
        if (pos > 3) pos = 3;
        gFpsSlot = overlayShowMessage(fpsStr, 0, (OverlayPosition)pos);

        if (!gFpsVisible && gFpsSlot >= 0)
            overlaySetMessageVisible(gFpsSlot, false);
    }
    else
    {
        overlayUpdateMessageText(gFpsSlot, fpsStr);
    }
}

void fpsOverlayToggleVisibility(void)
{
    if (gFpsSlot < 0)
    {
        gFpsVisible = !gFpsVisible;
        return;
    }
    gFpsVisible = !gFpsVisible;
    overlaySetMessageVisible(gFpsSlot, gFpsVisible);
}

bool fpsOverlayIsVisible(void)
{
    return gFpsVisible;
}

void fpsOverlaySetPosition(int pos)
{
    gFpsPosition = pos;
}

int fpsOverlayGetSlot(void)
{
    return gFpsSlot;
}