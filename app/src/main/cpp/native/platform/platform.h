// Platform layer: SDL1.2 compatibility, virtual pad, rendering, overlay hooks
#ifndef Z3T_PLATFORM_H
#define Z3T_PLATFORM_H
#include <SDL.h>
#include <string>

namespace z3t {

enum Btn { B_TRIANGLE=0, B_CIRCLE=1, B_CROSS=2, B_SQUARE=3, B_L=4, B_R=5,
           B_DOWN=6, B_LEFT=7, B_UP=8, B_RIGHT=9, B_SELECT=10, B_START=11, B_COUNT=12 };

// Context reported by the game so the overlay can adapt
enum Context { CTX_SCREEN = 0, CTX_GAME = 1, CTX_MENU = 2, CTX_TITLE = 3 };
typedef int  (*ContextFn)();
typedef void (*VoidFn)();
extern ContextFn gContextFn;     // set by main
extern VoidFn    gAutosaveFn;    // set by main (called when app goes to background)

// input sources (overlay writes these)
struct PadState { bool btn[B_COUNT]; int axis[4]; };
extern PadState gTouchPad;       // virtual on-screen controls
extern PadState gHwPad;          // physical gamepads + keyboard

// rendering info
struct View { int winW, winH; SDL_Rect game; SDL_Rect safe; };
extern View gView;

// settings (persisted by settings.cpp)
struct Settings {
    int  language;      // 0 auto, 1 english, 2 arabic
    int  scaleMode;     // 0 fit 4:3, 1 stretch, 2 integer
    int  smooth;        // 0 sharp, 1 smooth
    int  touchEnabled;  // 1
    int  opacity;       // 20..100
    int  sizePct;       // 60..160
    int  haptics;       // 1
    int  swapAB;        // 0
    int  showFps;       // 0
    int  autoHide;      // hide touch controls when a gamepad is used
    int  autoSave;      // save the current slot when the app goes to the background
    float bx[16], by[16], bs[16]; // button layout (0..1 of safe area), per-button scale
    int  hasLayout;
};
extern Settings gSet;
void settingsLoad();
void settingsSave();
void settingsDefaultLayout();

// language
bool isArabic();
int  currentLanguage();     // 1 en, 2 ar (resolved)

// android bridge
void openTelegram();
void vibrate(int ms);
std::string systemLanguage();
void getSafeInsets(int* l, int* t, int* r, int* b);

// overlay
void overlayInit(SDL_Renderer* r);
void overlayShutdown();
void overlayResetTextures();
bool overlayHandleEvent(const SDL_Event& e);   // true if consumed
void overlayDraw(SDL_Renderer* r);
bool overlayModal();           // settings/credits open -> game frozen
void overlayFrame();
void overlayDebugTouch(int ctl, bool down);           // per-frame update (button states)

}
#endif
