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

// The screen's refresh rate, read once (0 when unknown)
static float screenRefreshRate(void)
{
    static float rate = -1.0f;
    if (rate < 0.0f)
    {
        const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
        rate = mode ? mode->refresh_rate : 0.0f;
    }
    return rate;
}

// With VSYNC on (also switched in game) the swap already waits for the screen. At a refresh rate close to FPS_TARGET
// (59.94 Hz against 60) the limiter is left out: its own clock would drift against the screen's and drop frames. At
// another rate (60 on a 144 Hz screen) it stays, but a frame then lands on every third refresh, about 48 fps: a
// warning, once.
static bool vsyncReplacesLimiter(void)
{
    static bool warned = false;
    if (getConfig()->vsync == 0)
        return false;
    float rate = screenRefreshRate();
    if (rate > 0.0f && fabsf(rate - getConfig()->fpsTarget) <= 1.0f)
        return true;
    if (!warned)
    {
        warned = true;
        log_warn("VSync on with the frame rate limit at %.2f on a %.2f Hz screen: the game may run slower than its "
                 "speed. Set FPS_TARGET to the screen's rate, or turn FPS_LIMITER_ENABLED off.",
                 getConfig()->fpsTarget, rate);
    }
    return false;
}

void frameTiming()
{
    if (vsyncReplacesLimiter())
    {
        fpsLimit.frameEnd = clockNow();
        return;
    }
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