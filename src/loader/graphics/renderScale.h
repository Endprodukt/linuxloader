#pragma once

// The game's frame drawn at a larger (or smaller) size than the one it computes, at the OpenGL level: the game keeps
// its own size everywhere (window, cameras, menus), and the frames it draws in, the window's and those of its own
// that have the window's size or a half, a quarter... of it, are made at the chosen size, its viewports and copies
// following. Cruis'n Blast (1360x768), with WIDTH and HEIGHT.

#ifdef __cplusplus
extern "C"
{
#endif

    // Once the game's size is known (startSDL): 1 and the size to draw at when the scaling is on
    int renderScaleSetup(int gameWidth, int gameHeight, int *drawWidth, int *drawHeight);
    int renderScaleActive(void);
    float renderScaleX(void);
    float renderScaleY(void);
    int renderScaleDrawWidth(void);
    int renderScaleDrawHeight(void);
    // Ultra wide (an internal resolution wider than the game's shape, ultraWideGame, and the aspect ratio 21:9, as
    // at the start): how much wider its 3D view is made (Hor+, cruisnBlast.c), the frame shown at its own shape; 1
    // otherwise
    float renderScaleWiden(void);
    // The shape of the picture in a frame of that size: while scaled, the game's (its 16:9 picture squeezed into a
    // 4:3 640x480 is still 16:9), or the ultra wide frame's own; the frame's otherwise
    float renderScaleAspect(int frameWidth, int frameHeight);
    // The ultra wide 2D (HUD, menus, cruisnBlast.c): while on, what the game draws in the window goes to the middle
    // at its own 16:9 shape
    void renderScalePillar(int on);
    // The ultra wide frame shown cut to its middle at the game's shape, black on the sides (Cruis'n Blast's car
    // choice, cruisnBlast.c; blitPresent); renderScaleNarrowed: 1 while so
    void renderScaleNarrow(int on);
    int renderScaleNarrowed(void);

    // The game's calls, on its thread with its context current; each does nothing while the scaling is off
    void rsViewport(int *x, int *y, int *width, int *height);
    void rsScissor(int *x, int *y, int *width, int *height);
    void rsTexImage2D(unsigned int target, int level, int *width, int *height, const void *pixels);
    void rsTexSubImage2D(unsigned int target, int level, int *xoffset, int *yoffset, int *width, int *height);
    void rsRenderbufferStorage(int *width, int *height);
    void rsFramebufferTexture(unsigned int target, unsigned int attachment, unsigned int texture);
    void rsFramebufferRenderbuffer(unsigned int target, unsigned int attachment, unsigned int renderbuffer);
    void rsBlitFramebuffer(int *srcX0, int *srcY0, int *srcX1, int *srcY1, int *dstX0, int *dstY0, int *dstX1, int *dstY1);
    void rsCopyTexSubImage2D(unsigned int target, int *xoffset, int *yoffset, int *x, int *y, int *width, int *height);
    void rsReadPixels(int *x, int *y, int *width, int *height);
    void rsGetIntegerv(unsigned int pname, int *params);
    void rsGetTexLevelParameteriv(unsigned int target, unsigned int pname, int *params);
    void rsGetRenderbufferParameteriv(unsigned int pname, int *params);
    void rsDeleteTextures(int n, const unsigned int *textures);
    void rsDeleteRenderbuffers(int n, const unsigned int *renderbuffers);
    void rsDeleteFramebuffers(int n, const unsigned int *framebuffers);

#ifdef __cplusplus
}
#endif
