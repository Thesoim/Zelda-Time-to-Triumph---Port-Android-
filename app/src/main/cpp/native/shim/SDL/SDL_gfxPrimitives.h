// Minimal replacement for the single SDL_gfx primitive the game uses.
#ifndef Z3T_GFXPRIM_H
#define Z3T_GFXPRIM_H
#include <SDL.h>
static inline int filledEllipseRGBA(SDL_Surface* s, Sint16 cx, Sint16 cy, Sint16 rx, Sint16 ry, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (!s || rx < 0 || ry < 0) return -1;
    (void)a;
    Uint32 col = SDL_MapRGB(s->format, r, g, b);
    if (ry == 0 || rx == 0) { SDL_Rect q = { cx - rx, cy - ry, rx * 2 + 1, ry * 2 + 1 }; SDL_FillRect(s, &q, col); return 0; }
    for (int dy = -ry; dy <= ry; dy++) {
        double t = 1.0 - (double)(dy * dy) / (double)(ry * ry);
        if (t < 0) continue;
        int dx = (int)(rx * __builtin_sqrt(t) + 0.5);
        SDL_Rect q = { cx - dx, cy + dy, dx * 2 + 1, 1 };
        SDL_FillRect(s, &q, col);
    }
    return 0;
}
#endif
