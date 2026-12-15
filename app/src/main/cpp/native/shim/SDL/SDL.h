// SDL 1.2 compatibility header on top of SDL2 (Zelda: Time to Triumph Android port)
#ifndef Z3T_SDL12_SHIM_H
#define Z3T_SDL12_SHIM_H
#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SDL_SRCCOLORKEY 0x00001000
#define SDL_SRCALPHA    0x00010000
#define SDL_HWSURFACE   0
#define SDL_SWSURFACE   0
#define SDL_DOUBLEBUF   0
#define SDL_FULLSCREEN  0x80000000u

/* SDL 1.2 key codes (the game indexes the key-state array with them) */
#undef SDLK_RETURN
#undef SDLK_ESCAPE
#undef SDLK_SPACE
#undef SDLK_UP
#undef SDLK_DOWN
#undef SDLK_RIGHT
#undef SDLK_LEFT
#undef SDLK_LCTRL
#undef SDLK_LSHIFT
#undef SDLK_CAPSLOCK
#undef SDLK_F1
#undef SDLK_F4
#define SDLK_RETURN 13
#define SDLK_ESCAPE 27
#define SDLK_SPACE 32
#define SDLK_UP 273
#define SDLK_DOWN 274
#define SDLK_RIGHT 275
#define SDLK_LEFT 276
#define SDLK_KP1 257
#define SDLK_KP2 258
#define SDLK_KP3 259
#define SDLK_KP4 260
#define SDLK_KP5 261
#define SDLK_KP6 262
#define SDLK_KP7 263
#define SDLK_KP8 264
#define SDLK_KP9 265
#define SDLK_CAPSLOCK 301
#define SDLK_LSHIFT 304
#define SDLK_LCTRL 306
#define SDLK_F1 282
#define SDLK_F4 285

SDL_Surface* z3t_SetVideoMode(int w, int h, int bpp, Uint32 flags);
void         z3t_Flip(SDL_Surface* s);
SDL_Surface* z3t_DisplayFormat(SDL_Surface* s);
int          z3t_SetAlpha(SDL_Surface* s, Uint32 flags, Uint8 alpha);
Uint8*       z3t_GetKeyState(int* numkeys);
int          z3t_PollEvent(SDL_Event* e);
SDL_Joystick* z3t_JoystickOpen(int idx);
Uint8        z3t_JoystickGetButton(SDL_Joystick* j, int b);
Sint16       z3t_JoystickGetAxis(SDL_Joystick* j, int a);
void         z3t_WM_SetCaption(const char* t, const char* i);

#define SDL_SetVideoMode z3t_SetVideoMode
#define SDL_Flip z3t_Flip
#define SDL_DisplayFormat z3t_DisplayFormat
#define SDL_SetAlpha z3t_SetAlpha
#define SDL_GetKeyState z3t_GetKeyState
#define SDL_PollEvent z3t_PollEvent
#define SDL_JoystickOpen z3t_JoystickOpen
#define SDL_JoystickGetButton z3t_JoystickGetButton
#define SDL_JoystickGetAxis z3t_JoystickGetAxis
#define SDL_WM_SetCaption z3t_WM_SetCaption

#ifdef __cplusplus
}
#endif
#endif
