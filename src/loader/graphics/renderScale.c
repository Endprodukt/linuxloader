// The game's frame drawn at another size than the one it computes, at the OpenGL level (see renderScale.h).
//
// Cruis'n Blast lays out its menus and HUD in pixels of its 1360x768 frame, some in its own 2D camera's and some in
// ones of their own: its size changed, they no longer fitted (its gDfltScreenW/H and its 2D camera tried before). Here
// it keeps 1360x768 everywhere, and only what it draws in is larger:
// - the window: the loader's offscreen framebuffer (fboId, blitStretching.c), made at the drawing size;
// - its own frames: a texture or renderbuffer allocated without data at the window's size or at a half, a quarter...
//   of it (its post-processing's), made that many times larger; a framebuffer is scaled when its first colour
//   attachment is (or, without one, its depth attachment);
// - in a scaled framebuffer, its viewports, and the rectangles of its blits and copies;
// - what it asks back (the viewport, a texture's or renderbuffer's size) answered in its own size.
// Its other frames (shadow maps, reflections, at sizes of their own) are left as they are.

#include <glad/gl.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "renderScale.h"
#include "blitStretching.h"
#include "../config/config.h"
#include "../log/log.h"

extern uint32_t gId;

static int active = 0, wide = 0;
static int pillar = 0;                 // the ultra wide 2D: the game's frame in the window's middle at its own shape
static int lastViewport[4], haveViewport = 0; // the game's last viewport in the window, in its own size
static int gameW = 0, gameH = 0, drawW = 0, drawH = 0;
static float scaleX = 1.0f, scaleY = 1.0f;

// Per-name flags of the game's objects (names are small integers, reused after a delete)
typedef struct
{
    unsigned char *v;
    unsigned int n;
} Flags;

static Flags texScaled, rbScaled, fbColour, fbDepth; // fb: 0 unknown, 1 kept, 2 scaled

static unsigned char flagGet(const Flags *f, unsigned int id)
{
    return id < f->n ? f->v[id] : 0;
}

static void flagSet(Flags *f, unsigned int id, unsigned char value)
{
    if (id >= f->n)
    {
        if (!value || id >= (1u << 22))
            return;
        unsigned int n = f->n ? f->n : 1024;
        while (n <= id)
            n *= 2;
        unsigned char *v = (unsigned char *)realloc(f->v, n);
        if (!v)
            return;
        memset(v + f->n, 0, n - f->n);
        f->v = v;
        f->n = n;
    }
    f->v[id] = value;
}

static int sx(int v)
{
    return (int)lroundf((float)v * scaleX);
}

static int sy(int v)
{
    return (int)lroundf((float)v * scaleY);
}

static int unsx(int v)
{
    return (int)lroundf((float)v / scaleX);
}

static int unsy(int v)
{
    return (int)lroundf((float)v / scaleY);
}

static void warnOnce(int *done, const char *what)
{
    if (*done)
        return;
    *done = 1;
    log_warn("Render scale: %s", what);
}

int renderScaleSetup(int gameWidth, int gameHeight, int *drawWidth, int *drawHeight)
{
    EmulatorConfig *config = getConfig();
    active = wide = 0;
    if (gId != CRUISN_BLAST || gameWidth <= 0 || gameHeight <= 0)
        return 0;
    // WIDTH and HEIGHT as config.c made them (one AUTO side derived, wider than 16:9 made 16:9 without 21:9)
    int chosen = config->internalWidth > 0 || config->internalHeight > 0;
    int width = chosen && config->width > 0 ? config->width : gameWidth;
    int height = chosen && config->height > 0 ? config->height : gameHeight;
    // Ultra wide (an internal resolution wider than the game, the launcher's 21:9 and 32:9 ones, with the aspect ratio
    // 21:9; set at the start, the frames being made at that size): its 3D view widened, its HUD at the edges
    // (cruisnBlast.c)
    wide = ultraWideGame() && config->aspectRatio == ASPECT_ULTRA_WIDE &&
           (float)width / (float)height > 1.01f * (float)gameWidth / (float)gameHeight;
    if (width == gameWidth && height == gameHeight)
        return 0;
    GLint maxSize = 0;
    glad_glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    if (maxSize > 0 && (width > maxSize || height > maxSize))
    {
        log_warn("Render scale: %d x %d is above the driver's largest texture (%d), the game's own size kept", width, height,
                 maxSize);
        return 0;
    }
    gameW = gameWidth;
    gameH = gameHeight;
    drawW = width;
    drawH = height;
    scaleX = (float)drawW / (float)gameW;
    scaleY = (float)drawH / (float)gameH;
    active = 1;
    *drawWidth = drawW;
    *drawHeight = drawH;
    log_warn("Render scale: the game's %d x %d frame drawn at %d x %d", gameW, gameH, drawW, drawH);
    return 1;
}

int renderScaleActive(void)
{
    return active;
}

float renderScaleX(void)
{
    return scaleX;
}

float renderScaleY(void)
{
    return scaleY;
}

int renderScaleDrawWidth(void)
{
    return drawW;
}

int renderScaleDrawHeight(void)
{
    return drawH;
}

float renderScaleAspect(int frameWidth, int frameHeight)
{
    if (active && !wide)
        return (float)gameW / (float)gameH;
    return (float)frameWidth / (float)frameHeight;
}

float renderScaleWiden(void)
{
    if (!active || !wide)
        return 1.0f;
    float widen = ((float)drawW / (float)drawH) / ((float)gameW / (float)gameH);
    return widen > 1.01f ? widen : 1.0f;
}

// The game's size, or a half, a quarter... of it (either rounding)
static int screenFraction(int width, int height)
{
    for (int n = 0; n <= 6; n++)
    {
        int w0 = gameW >> n, w1 = (gameW + (1 << n) - 1) >> n;
        int h0 = gameH >> n, h1 = (gameH + (1 << n) - 1) >> n;
        if ((width == w0 || width == w1) && (height == h0 || height == h1))
            return 1;
    }
    return 0;
}

static GLuint binding(GLenum pname)
{
    GLint id = 0;
    glad_glGetIntegerv(pname, &id);
    return (GLuint)id;
}

static GLuint boundFramebuffer(GLenum target)
{
    return binding(target == GL_READ_FRAMEBUFFER ? GL_READ_FRAMEBUFFER_BINDING : GL_DRAW_FRAMEBUFFER_BINDING);
}

static int framebufferScaled(GLuint fb)
{
    if (fb == 0 || fb == fboId)
        return 1; // the window: fboId is made at the drawing size (blitSetWidthandHeightSize)
    unsigned char colour = flagGet(&fbColour, fb);
    if (colour)
        return colour == 2;
    return flagGet(&fbDepth, fb) == 2;
}

static int isWindow(GLuint fb)
{
    return fb == 0 || fb == fboId;
}

// A rectangle of the game's frame in a scaled framebuffer; in the window during the 2D (pillar), at the frame's
// own shape in the middle
static void mapRect(GLuint fb, int *x, int *y, int *width, int *height)
{
    float kx = scaleX, offset = 0.0f;
    if (pillar && isWindow(fb))
    {
        kx = scaleY;
        offset = ((float)drawW - (float)gameW * scaleY) * 0.5f;
    }
    int x0 = (int)lroundf(offset + (float)*x * kx), x1 = (int)lroundf(offset + (float)(*x + *width) * kx);
    int y1 = sy(*y + *height);
    *y = sy(*y);
    *x = x0;
    *width = x1 - x0;
    *height = y1 - *y;
}

static void unmapRect(GLuint fb, int *r)
{
    float kx = scaleX, offset = 0.0f;
    if (pillar && isWindow(fb))
    {
        kx = scaleY;
        offset = ((float)drawW - (float)gameW * scaleY) * 0.5f;
    }
    int x0 = (int)lroundf(((float)r[0] - offset) / kx), x1 = (int)lroundf(((float)(r[0] + r[2]) - offset) / kx);
    int y1 = unsy(r[1] + r[3]);
    r[1] = unsy(r[1]);
    r[0] = x0;
    r[2] = x1 - x0;
    r[3] = y1 - r[1];
}

void rsViewport(int *x, int *y, int *width, int *height)
{
    if (!active)
        return;
    GLuint fb = boundFramebuffer(GL_DRAW_FRAMEBUFFER);
    if (!framebufferScaled(fb))
        return;
    if (isWindow(fb))
    {
        lastViewport[0] = *x;
        lastViewport[1] = *y;
        lastViewport[2] = *width;
        lastViewport[3] = *height;
        haveViewport = 1;
    }
    mapRect(fb, x, y, width, height);
}

void rsScissor(int *x, int *y, int *width, int *height)
{
    if (!active)
        return;
    GLuint fb = boundFramebuffer(GL_DRAW_FRAMEBUFFER);
    if (framebufferScaled(fb))
        mapRect(fb, x, y, width, height);
}

static int narrow = 0;

void renderScaleNarrow(int on)
{
    narrow = on;
}

int renderScaleNarrowed(void)
{
    return narrow && active && wide;
}

void renderScalePillar(int on)
{
    on = on && active && wide;
    if (on == pillar)
        return;
    pillar = on;
    // The viewport the game set before the switch, set again for it
    GLuint fb = boundFramebuffer(GL_DRAW_FRAMEBUFFER);
    if (haveViewport && isWindow(fb))
    {
        int x = lastViewport[0], y = lastViewport[1], width = lastViewport[2], height = lastViewport[3];
        mapRect(fb, &x, &y, &width, &height);
        glad_glViewport(x, y, width, height);
    }
}

void rsTexImage2D(unsigned int target, int level, int *width, int *height, const void *pixels)
{
    if (!active || target != GL_TEXTURE_2D)
        return;
    GLuint texture = binding(GL_TEXTURE_BINDING_2D);
    if (level == 0)
    {
        int scaled = !pixels && screenFraction(*width, *height);
        flagSet(&texScaled, texture, (unsigned char)scaled);
        if (!scaled)
            return;
    }
    else if (!flagGet(&texScaled, texture))
        return;
    *width = sx(*width) > 0 ? sx(*width) : 1;
    *height = sy(*height) > 0 ? sy(*height) : 1;
}

void rsTexSubImage2D(unsigned int target, int level, int *xoffset, int *yoffset, int *width, int *height)
{
    static int warned = 0;
    (void)level;
    (void)xoffset;
    (void)yoffset;
    (void)width;
    (void)height;
    if (active && target == GL_TEXTURE_2D && flagGet(&texScaled, binding(GL_TEXTURE_BINDING_2D)))
        warnOnce(&warned, "glTexSubImage2D into a scaled texture, left at its own size");
}

void rsRenderbufferStorage(int *width, int *height)
{
    if (!active)
        return;
    GLuint renderbuffer = binding(GL_RENDERBUFFER_BINDING);
    int scaled = screenFraction(*width, *height);
    flagSet(&rbScaled, renderbuffer, (unsigned char)scaled);
    if (!scaled)
        return;
    *width = sx(*width);
    *height = sy(*height);
}

static void attach(GLenum target, GLenum attachment, int known, int scaled)
{
    GLuint fb = boundFramebuffer(target);
    if (fb == 0 || fb == fboId)
        return;
    unsigned char value = known ? (scaled ? 2 : 1) : 0;
    if (attachment == GL_COLOR_ATTACHMENT0)
        flagSet(&fbColour, fb, value);
    else if (attachment == GL_DEPTH_ATTACHMENT || attachment == GL_DEPTH_STENCIL_ATTACHMENT || attachment == GL_STENCIL_ATTACHMENT)
        flagSet(&fbDepth, fb, value);
}

void rsFramebufferTexture(unsigned int target, unsigned int attachment, unsigned int texture)
{
    if (active)
        attach(target, attachment, texture != 0, flagGet(&texScaled, texture));
}

void rsFramebufferRenderbuffer(unsigned int target, unsigned int attachment, unsigned int renderbuffer)
{
    if (active)
        attach(target, attachment, renderbuffer != 0, flagGet(&rbScaled, renderbuffer));
}

void rsBlitFramebuffer(int *srcX0, int *srcY0, int *srcX1, int *srcY1, int *dstX0, int *dstY0, int *dstX1, int *dstY1)
{
    if (!active)
        return;
    if (framebufferScaled(boundFramebuffer(GL_READ_FRAMEBUFFER)))
    {
        *srcX0 = sx(*srcX0);
        *srcX1 = sx(*srcX1);
        *srcY0 = sy(*srcY0);
        *srcY1 = sy(*srcY1);
    }
    if (framebufferScaled(boundFramebuffer(GL_DRAW_FRAMEBUFFER)))
    {
        *dstX0 = sx(*dstX0);
        *dstX1 = sx(*dstX1);
        *dstY0 = sy(*dstY0);
        *dstY1 = sy(*dstY1);
    }
}

void rsCopyTexSubImage2D(unsigned int target, int *xoffset, int *yoffset, int *x, int *y, int *width, int *height)
{
    static int warnedSource = 0, warnedDestination = 0;
    if (!active || target != GL_TEXTURE_2D)
        return;
    int source = framebufferScaled(boundFramebuffer(GL_READ_FRAMEBUFFER));
    int destination = flagGet(&texScaled, binding(GL_TEXTURE_BINDING_2D));
    if (source && destination)
    {
        int x1 = sx(*x + *width), y1 = sy(*y + *height);
        *x = sx(*x);
        *y = sy(*y);
        *width = x1 - *x;
        *height = y1 - *y;
        *xoffset = sx(*xoffset);
        *yoffset = sy(*yoffset);
    }
    else if (source)
        warnOnce(&warnedSource, "glCopyTexSubImage2D from a scaled frame into a texture of its own size, a part copied");
    else if (destination)
        warnOnce(&warnedDestination, "glCopyTexSubImage2D into a scaled texture from a frame of its own size");
}

void rsReadPixels(int *x, int *y, int *width, int *height)
{
    static int warned = 0;
    (void)x;
    (void)y;
    (void)width;
    (void)height;
    if (active && framebufferScaled(boundFramebuffer(GL_READ_FRAMEBUFFER)))
        warnOnce(&warned, "glReadPixels from a scaled frame, its corner read");
}

void rsGetIntegerv(unsigned int pname, int *params)
{
    if (!active || !params || (pname != GL_VIEWPORT && pname != GL_SCISSOR_BOX))
        return;
    GLuint fb = boundFramebuffer(GL_DRAW_FRAMEBUFFER);
    if (framebufferScaled(fb))
        unmapRect(fb, params);
}

void rsGetTexLevelParameteriv(unsigned int target, unsigned int pname, int *params)
{
    if (!active || !params || target != GL_TEXTURE_2D || !flagGet(&texScaled, binding(GL_TEXTURE_BINDING_2D)))
        return;
    if (pname == GL_TEXTURE_WIDTH)
        *params = unsx(*params);
    else if (pname == GL_TEXTURE_HEIGHT)
        *params = unsy(*params);
}

void rsGetRenderbufferParameteriv(unsigned int pname, int *params)
{
    if (!active || !params || !flagGet(&rbScaled, binding(GL_RENDERBUFFER_BINDING)))
        return;
    if (pname == GL_RENDERBUFFER_WIDTH)
        *params = unsx(*params);
    else if (pname == GL_RENDERBUFFER_HEIGHT)
        *params = unsy(*params);
}

void rsDeleteTextures(int n, const unsigned int *textures)
{
    for (int i = 0; active && textures && i < n; i++)
        flagSet(&texScaled, textures[i], 0);
}

void rsDeleteRenderbuffers(int n, const unsigned int *renderbuffers)
{
    for (int i = 0; active && renderbuffers && i < n; i++)
        flagSet(&rbScaled, renderbuffers[i], 0);
}

void rsDeleteFramebuffers(int n, const unsigned int *framebuffers)
{
    for (int i = 0; active && framebuffers && i < n; i++)
    {
        flagSet(&fbColour, framebuffers[i], 0);
        flagSet(&fbDepth, framebuffers[i], 0);
    }
}
