// SDL 1.2 -> SDL2 compatibility + virtual gamepad + renderer
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>
#include <string>
#include "platform.h"

namespace z3t {
ContextFn gContextFn = 0;
VoidFn    gAutosaveFn = 0;
PadState  gTouchPad;
PadState  gHwPad;
View      gView;
}
using namespace z3t;
#ifndef SDL_SRCALPHA
#define SDL_SRCALPHA 0x00010000
#endif

static SDL_Window*   sWin = 0;
static SDL_Renderer* sRen = 0;
static SDL_Texture*  sTex = 0;
static SDL_Surface*  sScreen = 0;
static Uint8 sKeys[512];
static std::deque<SDL_Event> sPending;
static bool  sPrevPad[B_COUNT];
static long  sFrame = 0;
static bool  sQuit = false;

// scripted automation (host testing only)
struct ScriptEv { long f; int btn; int down; };
static std::vector<ScriptEv> sScript;
static std::vector<std::pair<long,std::string> > sShots;
static long sMaxFrames = -1;
static bool sScriptPad[B_COUNT];

static std::vector<SDL_GameController*> sPads;
static std::vector<SDL_Joystick*> sRawPads;

static void parseScript() {
    const char* s = getenv("Z3T_SCRIPT");   // "frame:p|r:btn,..."
    if (s) {
        std::string str(s); size_t i = 0;
        while (i < str.size()) {
            size_t j = str.find(',', i); if (j == std::string::npos) j = str.size();
            std::string tok = str.substr(i, j - i); i = j + 1;
            long f; char c; int b;
            if (sscanf(tok.c_str(), "%ld:%c:%d", &f, &c, &b) == 3) { ScriptEv e = { f, b, c == 'p' }; sScript.push_back(e); }
        }
    }
    s = getenv("Z3T_SHOTS");                // "frame:path,..."
    if (s) {
        std::string str(s); size_t i = 0;
        while (i < str.size()) {
            size_t j = str.find(',', i); if (j == std::string::npos) j = str.size();
            std::string tok = str.substr(i, j - i); i = j + 1;
            size_t c = tok.find(':');
            if (c != std::string::npos) sShots.push_back(std::make_pair(atol(tok.substr(0, c).c_str()), tok.substr(c + 1)));
        }
    }
    s = getenv("Z3T_MAXFRAMES"); if (s) sMaxFrames = atol(s);
}

static void openController(int idx) {
    if (SDL_IsGameController(idx)) {
        SDL_GameController* c = SDL_GameControllerOpen(idx);
        if (c) sPads.push_back(c);
    } else {
        SDL_Joystick* j = SDL_JoystickOpen(idx);
        if (!j) return;
        const char* nm = SDL_JoystickName(j);
        // only real pads: at least 4 buttons and 2 axes, and never sensors / accelerometers / keyboards
        bool sensor = nm && (strstr(nm, "ccelerometer") || strstr(nm, "ensor") || strstr(nm, "gyro") || strstr(nm, "Gyro"));
        if (sensor || SDL_JoystickNumButtons(j) < 4 || SDL_JoystickNumAxes(j) < 2) { SDL_JoystickClose(j); return; }
        sRawPads.push_back(j);
    }
}

static int stickVal(int v) { const int dz = 11500; return v > dz ? 32767 : (v < -dz ? -32767 : 0); }

static void pollHardwarePads() {
    PadState& p = gHwPad;
    bool kb[B_COUNT]; memcpy(kb, p.btn, sizeof(kb)); (void)kb;
    memset(p.btn, 0, sizeof(p.btn)); memset(p.axis, 0, sizeof(p.axis));
    for (size_t i = 0; i < sPads.size(); i++) {
        SDL_GameController* c = sPads[i];
        if (!SDL_GameControllerGetAttached(c)) continue;
        #define GB(x) SDL_GameControllerGetButton(c, x)
        bool a = GB(SDL_CONTROLLER_BUTTON_A), b = GB(SDL_CONTROLLER_BUTTON_B);
        if (gSet.swapAB) { bool t = a; a = b; b = t; }
        p.btn[B_CROSS] |= a; p.btn[B_CIRCLE] |= b;
        p.btn[B_SQUARE] |= GB(SDL_CONTROLLER_BUTTON_X); p.btn[B_TRIANGLE] |= GB(SDL_CONTROLLER_BUTTON_Y);
        p.btn[B_L] |= GB(SDL_CONTROLLER_BUTTON_LEFTSHOULDER); p.btn[B_R] |= GB(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        p.btn[B_SELECT] |= GB(SDL_CONTROLLER_BUTTON_BACK); p.btn[B_START] |= GB(SDL_CONTROLLER_BUTTON_START);
        p.btn[B_UP] |= GB(SDL_CONTROLLER_BUTTON_DPAD_UP); p.btn[B_DOWN] |= GB(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        p.btn[B_LEFT] |= GB(SDL_CONTROLLER_BUTTON_DPAD_LEFT); p.btn[B_RIGHT] |= GB(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000) p.btn[B_L] = true;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000) p.btn[B_R] = true;
        int lx = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX), ly = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY);
        int rx = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX), ry = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTY);
        if (!p.axis[0]) p.axis[0] = stickVal(lx); if (!p.axis[1]) p.axis[1] = stickVal(ly);
        if (!p.axis[2]) p.axis[2] = stickVal(rx); if (!p.axis[3]) p.axis[3] = stickVal(ry);
        #undef GB
    }
    for (size_t i = 0; i < sRawPads.size(); i++) {   // generic joysticks without a mapping
        SDL_Joystick* j = sRawPads[i];
        if (!SDL_JoystickGetAttached(j)) continue;
        int nb = SDL_JoystickNumButtons(j);
        #define JB(n) ((n) < nb && SDL_JoystickGetButton(j, n))
        bool a = JB(0), b = JB(1);
        if (gSet.swapAB) { bool t = a; a = b; b = t; }
        p.btn[B_CROSS] |= a; p.btn[B_CIRCLE] |= b; p.btn[B_SQUARE] |= JB(2); p.btn[B_TRIANGLE] |= JB(3);
        p.btn[B_L] |= JB(4); p.btn[B_R] |= JB(5); p.btn[B_SELECT] |= JB(6); p.btn[B_START] |= JB(7);
        #undef JB
        if (SDL_JoystickNumHats(j) > 0) {
            Uint8 h = SDL_JoystickGetHat(j, 0);
            p.btn[B_UP] |= (h & SDL_HAT_UP) != 0; p.btn[B_DOWN] |= (h & SDL_HAT_DOWN) != 0;
            p.btn[B_LEFT] |= (h & SDL_HAT_LEFT) != 0; p.btn[B_RIGHT] |= (h & SDL_HAT_RIGHT) != 0;
        }
        int na = SDL_JoystickNumAxes(j);
        if (na >= 2) { if (!p.axis[0]) p.axis[0] = stickVal(SDL_JoystickGetAxis(j, 0)); if (!p.axis[1]) p.axis[1] = stickVal(SDL_JoystickGetAxis(j, 1)); }
        if (na >= 4) { if (!p.axis[2]) p.axis[2] = stickVal(SDL_JoystickGetAxis(j, 2)); if (!p.axis[3]) p.axis[3] = stickVal(SDL_JoystickGetAxis(j, 3)); }
    }
    for (int i = 0; i < B_COUNT; i++) if (sScriptPad[i]) p.btn[i] = true;
    // keyboard -> pad
    const Uint8* ks = SDL_GetKeyboardState(NULL);
    if (ks[SDL_SCANCODE_ESCAPE] || ks[SDL_SCANCODE_AC_BACK]) p.btn[B_START] = true;
    if (ks[SDL_SCANCODE_F1]) p.btn[B_SELECT] = true;
}

static bool padCombined(int i) {
    return gTouchPad.btn[i] || gHwPad.btn[i];
}

static void queuePadEvents() {
    for (int i = 0; i < B_COUNT; i++) {
        bool now = padCombined(i);
        if (now != sPrevPad[i]) {
            SDL_Event e; memset(&e, 0, sizeof(e));
            e.type = now ? SDL_JOYBUTTONDOWN : SDL_JOYBUTTONUP;
            e.jbutton.which = 0; e.jbutton.button = (Uint8)i; e.jbutton.state = now ? SDL_PRESSED : SDL_RELEASED;
            sPending.push_back(e);
            sPrevPad[i] = now;
        }
    }
}

static void updateKeyState() {
    const Uint8* ks = SDL_GetKeyboardState(NULL);
    memset(sKeys, 0, sizeof(sKeys));
    sKeys[273] = ks[SDL_SCANCODE_UP] || ks[SDL_SCANCODE_W];
    sKeys[274] = ks[SDL_SCANCODE_DOWN] || ks[SDL_SCANCODE_S];
    sKeys[276] = ks[SDL_SCANCODE_LEFT] || ks[SDL_SCANCODE_A];
    sKeys[275] = ks[SDL_SCANCODE_RIGHT] || ks[SDL_SCANCODE_D];
    sKeys[13] = ks[SDL_SCANCODE_RETURN] || padCombined(B_CROSS);
    sKeys[32] = ks[SDL_SCANCODE_SPACE];
    sKeys[304] = ks[SDL_SCANCODE_LSHIFT];
    sKeys[306] = ks[SDL_SCANCODE_LCTRL];
    sKeys[301] = ks[SDL_SCANCODE_CAPSLOCK];
    sKeys['z'] = ks[SDL_SCANCODE_Z]; sKeys['x'] = ks[SDL_SCANCODE_X]; sKeys['c'] = ks[SDL_SCANCODE_C];
    sKeys['m'] = ks[SDL_SCANCODE_M]; sKeys['l'] = ks[SDL_SCANCODE_L]; sKeys['i'] = ks[SDL_SCANCODE_I];
    sKeys['o'] = ks[SDL_SCANCODE_O]; sKeys['p'] = ks[SDL_SCANCODE_P]; sKeys['t'] = ks[SDL_SCANCODE_T];
    sKeys[';'] = ks[SDL_SCANCODE_SEMICOLON];
    // keys 'w' (sword alt) intentionally not bound: W is movement on the keyboard
}

static void layoutView() {
    int w, h; SDL_GetRendererOutputSize(sRen, &w, &h);
    gView.winW = w; gView.winH = h;
    int l = 0, t = 0, r = 0, b = 0; getSafeInsets(&l, &t, &r, &b);
    gView.safe.x = l; gView.safe.y = t; gView.safe.w = w - l - r; gView.safe.h = h - t - b;
    SDL_Rect a = gView.safe; SDL_Rect g;
    if (gSet.scaleMode == 1) g = a;
    else {
        int gw, gh;
        if (a.w * 240 >= a.h * 320) { gh = a.h; gw = gh * 4 / 3; } else { gw = a.w; gh = gw * 3 / 4; }
        if (gSet.scaleMode == 2 && gw >= 320 && gh >= 240) { int k = gw / 320; int k2 = gh / 240; if (k2 < k) k = k2; if (k < 1) k = 1; gw = 320 * k; gh = 240 * k; }
        g.w = gw; g.h = gh; g.x = a.x + (a.w - gw) / 2; g.y = a.y + (a.h - gh) / 2;
    }
    gView.game = g;
}

static int sSmoothApplied = -1;
static void createTexture() {
    sSmoothApplied = gSet.smooth;
    if (sTex) SDL_DestroyTexture(sTex);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, gSet.smooth ? "1" : "0");
    sTex = SDL_CreateTexture(sRen, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 320, 240);
}

extern "C" {

SDL_Surface* z3t_SetVideoMode(int, int, int, Uint32) {
    if (sScreen) return sScreen;
    settingsLoad();
    parseScript();
    memset(sKeys, 0, sizeof(sKeys));
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");   // phones expose the accelerometer as a fake joystick: never use it
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK);
    Uint32 wf = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
#ifdef __ANDROID__
    wf |= SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif
    sWin = SDL_CreateWindow("Zelda: Time to Triumph", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 540, wf);
    if (!sWin) { fprintf(stderr, "window: %s\n", SDL_GetError()); exit(1); }
    sRen = SDL_CreateRenderer(sWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!sRen) sRen = SDL_CreateRenderer(sWin, -1, SDL_RENDERER_SOFTWARE);
    if (!sRen) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); exit(1); }
    sScreen = SDL_CreateRGBSurface(0, 320, 240, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    createTexture();
    overlayInit(sRen);
    for (int i = 0; i < SDL_NumJoysticks(); i++) openController(i);
    return sScreen;
}

void z3t_Flip(SDL_Surface* s) {
    if (!sRen) return;
    if (!sTex || sSmoothApplied != gSet.smooth) createTexture();
    SDL_Surface* src = s ? s : sScreen;
    SDL_UpdateTexture(sTex, NULL, src->pixels, src->pitch);
    layoutView();
    SDL_SetRenderDrawColor(sRen, 0, 0, 0, 255);
    SDL_RenderClear(sRen);
    SDL_RenderCopy(sRen, sTex, NULL, &gView.game);
    overlayDraw(sRen);
    for (size_t i = 0; i < sShots.size(); i++) if (sShots[i].first == sFrame) SDL_SaveBMP(src, (sShots[i].second + ".game.bmp").c_str());
    // full window capture for overlay checks
    for (size_t i = 0; i < sShots.size(); i++) if (sShots[i].first == sFrame) {
        int w, h; SDL_GetRendererOutputSize(sRen, &w, &h);
        SDL_Surface* cap = SDL_CreateRGBSurface(0, w, h, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        SDL_RenderReadPixels(sRen, NULL, SDL_PIXELFORMAT_ARGB8888, cap->pixels, cap->pitch);
        SDL_SaveBMP(cap, (sShots[i].second + ".win.bmp").c_str()); SDL_FreeSurface(cap);
    }
    SDL_RenderPresent(sRen);
    sFrame++;
    if (sMaxFrames >= 0 && sFrame >= sMaxFrames) { sQuit = true; }
}

SDL_Surface* z3t_DisplayFormat(SDL_Surface* s) {
    if (!s) return NULL;
    SDL_Surface* r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGB888, 0);
    return r;
}

int z3t_SetAlpha(SDL_Surface* s, Uint32 flags, Uint8 alpha) {
    if (flags & SDL_SRCALPHA) { SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND); SDL_SetSurfaceAlphaMod(s, alpha); }
    else { SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE); SDL_SetSurfaceAlphaMod(s, 255); }
    return 0;
}

Uint8* z3t_GetKeyState(int* n) { if (n) *n = 512; updateKeyState(); if (overlayModal()) memset(sKeys, 0, sizeof(sKeys)); return sKeys; }

int z3t_PollEvent(SDL_Event* out) {
    if (!sPending.empty()) { *out = sPending.front(); sPending.pop_front(); return 1; }
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT: *out = e; return 1;
        case SDL_CONTROLLERDEVICEADDED: case SDL_JOYDEVICEADDED:
            if (e.type == SDL_CONTROLLERDEVICEADDED) openController(e.cdevice.which);
            else if (!SDL_IsGameController(e.jdevice.which)) openController(e.jdevice.which);
            break;
        case SDL_CONTROLLERDEVICEREMOVED: case SDL_JOYDEVICEREMOVED: {
            for (size_t i = 0; i < sPads.size(); i++) if (!SDL_GameControllerGetAttached(sPads[i])) { SDL_GameControllerClose(sPads[i]); sPads.erase(sPads.begin() + i); break; }
            for (size_t i = 0; i < sRawPads.size(); i++) if (!SDL_JoystickGetAttached(sRawPads[i])) { SDL_JoystickClose(sRawPads[i]); sRawPads.erase(sRawPads.begin() + i); break; }
            break; }
        case SDL_APP_TERMINATING: case SDL_APP_WILLENTERBACKGROUND:
            if (gAutosaveFn && gSet.autoSave) gAutosaveFn();
            settingsSave();
            break;
        case SDL_RENDER_DEVICE_RESET: case SDL_RENDER_TARGETS_RESET:
            createTexture(); overlayResetTextures(); break;
        default:
            overlayHandleEvent(e);
            break;
        }
    }
    // scripted input (host tests)
    for (size_t i = 0; i < sScript.size(); i++) if (sScript[i].f == sFrame) { if (sScript[i].btn >= 200) { overlayDebugTouch(sScript[i].btn - 200, sScript[i].down != 0); } else if (sScript[i].btn == 100) { if (sScript[i].down) { SDL_Event k; memset(&k, 0, sizeof(k)); k.type = SDL_KEYDOWN; k.key.keysym.sym = SDLK_F2; overlayHandleEvent(k); } } else sScriptPad[sScript[i].btn] = sScript[i].down != 0; sScript[i].f = -1; }
    overlayFrame();
    pollHardwarePads();
    queuePadEvents();
    if (sQuit) { SDL_Event q; memset(&q, 0, sizeof(q)); q.type = SDL_QUIT; sPending.push_back(q); sQuit = false; }
    if (!sPending.empty()) { *out = sPending.front(); sPending.pop_front(); return 1; }
    return 0;
}

SDL_Joystick* z3t_JoystickOpen(int) { return (SDL_Joystick*)(size_t)1; }

Uint8 z3t_JoystickGetButton(SDL_Joystick*, int b) {
    if (b < 0 || b >= B_COUNT) return 0;
    if (overlayModal()) return 0;
    return padCombined(b) ? 1 : 0;
}

Sint16 z3t_JoystickGetAxis(SDL_Joystick*, int a) {
    if (a < 0 || a > 3 || overlayModal()) return 0;
    int v = gTouchPad.axis[a]; if (!v) v = gHwPad.axis[a];
    return (Sint16)v;
}

void z3t_WM_SetCaption(const char*, const char*) {}

} // extern C
