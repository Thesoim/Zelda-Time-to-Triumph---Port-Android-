// On-screen touch controls, settings and credits (pixel-art, drawn over the game)
#include <SDL.h>
#include <SDL_image.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "platform.h"
#include "../../game/Arabic.h"
#include "../../assets/ui_atlas.h"

namespace z3t {

enum { C_STICK, C_A, C_B, C_X, C_Y, C_L, C_R, C_START, C_SELECT, C_ITEMS, C_MONSTERS, C_FISH, C_BARTER, C_LOOK, C_GEAR, C_COUNT };
enum Shape { SH_ROUND, SH_PILL, SH_SMALL, SH_STICK };
struct CtlInfo { int shape; int btn; const UiRect* icon; const char* label; };
static const CtlInfo kCtl[C_COUNT] = {
    { SH_STICK, -1,       &ui::knob,     0 },
    { SH_ROUND, B_CROSS,  &ui::i_hand,   "A" },
    { SH_ROUND, B_CIRCLE, &ui::i_bubble, "B" },
    { SH_ROUND, B_SQUARE, &ui::i_sword,  "X" },
    { SH_ROUND, B_TRIANGLE, &ui::i_bomb, "Y" },
    { SH_PILL,  B_L,      &ui::i_map,    "L" },
    { SH_PILL,  B_R,      &ui::i_boot,   "R" },
    { SH_SMALL, B_START,  &ui::i_pause,  0 },
    { SH_SMALL, B_SELECT, &ui::i_help,   0 },
    { SH_ROUND, B_RIGHT,  &ui::i_bag,    0 },
    { SH_ROUND, B_UP,     &ui::i_skull,  0 },
    { SH_ROUND, B_DOWN,   &ui::i_fish,   0 },
    { SH_ROUND, B_LEFT,   &ui::i_sack,   0 },
    { SH_ROUND, -1,       &ui::i_eye,    0 },
    { SH_SMALL, -1,       &ui::i_gear,   0 },
};

enum Mode { M_NONE, M_SETTINGS, M_CREDITS, M_EDIT };
static Mode sMode = M_NONE;
static SDL_Renderer* sR = 0;
static SDL_Texture *sTexUi = 0, *sTexFont = 0, *sTexAr = 0;
static bool sHwActive = false;
static bool sCreditsGuard = false;
static int  sTapPulse = 0;                 // frames to hold A after a tap on the screen (menus)
static bool sPressed[C_COUNT];
static int  sSel = -1;                     // selected control in edit mode
static int  sRow = 0;                      // keyboard/gamepad highlighted row in settings
static bool sPrevHw[B_COUNT];
static Uint32 sFpsT = 0; static int sFpsN = 0, sFps = 0;

struct Finger { int ctl; float sx, sy; float ox, oy; bool moved; int ui; Uint32 t0; float x0, y0; bool gest; };
static int sDirPulse[4] = { 0, 0, 0, 0 };   // L R U D pulses from swipes in menus
static int sBackPulse = 0;                   // long press = B in menus
static std::map<SDL_FingerID, Finger> sFingers;
static float sStickX = 0, sStickY = 0;       // normalized stick vector for drawing
static int sStickFinger = -1;

// ---------- helpers ----------
static int ctx() { return gContextFn ? gContextFn() : CTX_GAME; }
static bool touchVisible() { return gSet.touchEnabled && !(gSet.autoHide && sHwActive); }
static int usc() { int s = gView.safe.h / 190; if (s < 1) s = 1; if (s > 6) s = 6; return s; }

struct Geo { float cx, cy, w, h; };   // pixels
static Geo geo(int c) {
    const SDL_Rect& S = gView.safe;
    float base = 0.185f * S.h * gSet.sizePct / 100.0f * gSet.bs[c];
    Geo g; g.cx = S.x + gSet.bx[c] * S.w; g.cy = S.y + gSet.by[c] * S.h;
    switch (kCtl[c].shape) {
        case SH_ROUND: g.w = g.h = base; break;
        case SH_PILL:  g.w = base * 1.35f; g.h = base * 0.68f; break;
        case SH_SMALL: g.w = base * 0.95f; g.h = base * 0.55f; break;
        default:       g.w = g.h = base * 2.1f; break;
    }
    return g;
}

static bool visibleCtl(int c) {
    if (sMode == M_EDIT) return true;
    int x = ctx();
    if (x == CTX_GAME) return true;                       // real gameplay: every control
    if (x == CTX_MENU) return c == C_STICK || c == C_A || c == C_B || c == C_START || c == C_SELECT || c == C_GEAR;   // inventory / dialogs inside the game
    if (x == CTX_TITLE) return c == C_GEAR;               // main screen: only the settings gear
    return false;                                         // logo, intro, selection, options, map screens ... : no on-screen buttons
}
static bool menuScreen() { int x = ctx(); return x == CTX_SCREEN || x == CTX_TITLE; }   // navigated with taps / swipes

static bool hit(int c, float px, float py) {
    Geo g = geo(c);
    float dx = px - g.cx, dy = py - g.cy;
    switch (kCtl[c].shape) {
        case SH_ROUND: return dx * dx + dy * dy <= (g.w * 0.62f) * (g.w * 0.62f);
        case SH_STICK: return dx * dx + dy * dy <= (g.w * 0.75f) * (g.w * 0.75f);
        default: return fabsf(dx) <= g.w * 0.62f && fabsf(dy) <= g.h * 0.75f;
    }
}

// ---------- textures ----------
static SDL_Texture* loadTex(const char* path, bool colorkey) {
    SDL_Surface* s = IMG_Load(path);
    if (!s) { SDL_Log("overlay: cannot load %s", path); return 0; }
    if (colorkey) SDL_SetColorKey(s, SDL_TRUE, SDL_MapRGB(s->format, 0, 0, 255));
    SDL_Texture* t = SDL_CreateTextureFromSurface(sR, s);
    SDL_FreeSurface(s);
    return t;
}
static void loadAll() {
    if (sTexUi) SDL_DestroyTexture(sTexUi); if (sTexFont) SDL_DestroyTexture(sTexFont); if (sTexAr) SDL_DestroyTexture(sTexAr);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    sTexUi = loadTex("data/images/z3t/ui.png", false);
    sTexFont = loadTex("data/images/texte/font.png", true);
    sTexAr = loadTex("data/images/texte/font_ar.png", true);
    if (sTexUi) SDL_SetTextureBlendMode(sTexUi, SDL_BLENDMODE_BLEND);
}
void overlayInit(SDL_Renderer* r) { sR = r; loadAll(); }
void overlayShutdown() {}
void overlayResetTextures() { loadAll(); }
bool overlayModal() { return sMode == M_SETTINGS || sMode == M_CREDITS || sMode == M_EDIT; }

// ---------- text ----------
static bool latinRect(int val, SDL_Rect& s) {
    s.w = 8; s.h = 16; s.x = 0; s.y = 0;
    if (val == 32) return false;
    if (val == 47) { s.x = 52; s.y = 151; } else if (val == 64) { s.x = 4; s.y = 151; }
    else if (val == 58) { s.x = 83; s.y = 135; } else if (val == 37) { s.x = 101; s.y = 135; }
    else if (val == 62) { s.x = 100; s.y = 151; } else if (val == 60) { s.x = 84; s.y = 151; }
    else if (val >= 48 && val <= 57) { s.x = 3 + 16 * ((val - 48) % 5); s.y = 103 + 16 * ((val - 48) / 5); }
    else if (val >= 97 && val <= 122) { s.x = 4 + 16 * ((val - 97) % 10); s.y = 52 + 16 * ((val - 97) / 10); }
    else if (val >= 65 && val <= 90) { s.x = 6 + 16 * ((val - 65) % 10); s.y = 2 + 16 * ((val - 65) / 10); }
    else if (val == 45) { s.x = 102; s.y = 34; } else if (val == 46) { s.x = 118; s.y = 34; } else if (val == 44) { s.x = 134; s.y = 34; }
    else if (val == 33) { s.x = 3; s.y = 135; } else if (val == 63) { s.x = 19; s.y = 135; }
    else if (val == 40) { s.x = 35; s.y = 135; } else if (val == 41) { s.x = 51; s.y = 135; } else if (val == 39) { s.x = 67; s.y = 135; }
    else return false;
    return true;
}

enum Anchor { A_LEFT, A_RIGHT, A_CENTER };
static int strWidth(const std::string& en, bool* arOut = 0) {
    if (Arabic::enabled()) {
        std::string t = Arabic::translate(en);
        if (t != en) { if (arOut) *arOut = true; return Arabic::width(Arabic::prepare(t)); }
    }
    if (arOut) *arOut = false;
    return (int)en.size() * 6;
}
static void drawGlyphLatin(int c, int x, int y, int sc) {
    SDL_Rect s; if (!sTexFont || !latinRect(c, s)) return;
    SDL_Rect d = { x, y, s.w * sc, s.h * sc }; SDL_RenderCopy(sR, sTexFont, &s, &d);
}
// returns drawn width in pixels
static int drawStr(const std::string& en, int x, int y, int sc, Anchor an) {
    bool ar = false; int w = strWidth(en, &ar) * sc;
    int left = an == A_LEFT ? x : (an == A_RIGHT ? x - w : x - w / 2);
    if (ar) {
        std::string g = Arabic::prepare(Arabic::translate(en));
        std::vector<Arabic::Placed> pl; Arabic::layoutLine(g, w / sc, pl);
        int ch = Arabic::cellH();
        for (int pass = 0; pass < 2; pass++)
            for (size_t i = 0; i < pl.size(); i++) {
                unsigned char c = pl[i].c;
                if (c >= 0x80) {
                    if (!sTexAr) continue;
                    SDL_Rect s = { Arabic::glyphX(c), pass == 0 ? 0 : ch, Arabic::glyphW(c), ch };
                    SDL_Rect d = { left + pl[i].x * sc, y + sc, s.w * sc, s.h * sc };
                    SDL_RenderCopy(sR, sTexAr, &s, &d);
                } else if (pass == 1) drawGlyphLatin(c, left + pl[i].x * sc, y, sc);
            }
    } else {
        for (size_t i = 0; i < en.size(); i++) drawGlyphLatin((unsigned char)en[i], left + (int)i * 6 * sc, y, sc);
    }
    return w;
}

// Draw fixed English credits/version labels without consulting the selected game language.
static void drawEnglishStr(const std::string& text, int x, int y, int sc, Anchor an) {
    int w = (int)text.size() * 6 * sc;
    int left = an == A_LEFT ? x : (an == A_RIGHT ? x - w : x - w / 2);
    for (size_t i = 0; i < text.size(); ++i)
        drawGlyphLatin((unsigned char)text[i], left + (int)i * 6 * sc, y, sc);
}

static void drawArRaw(const std::string& utf8, int x, int y, int sc, Anchor an) {
    std::string g = Arabic::prepare(utf8); int w = Arabic::width(g) * sc;
    int left = an == A_LEFT ? x : (an == A_RIGHT ? x - w : x - w / 2);
    std::vector<Arabic::Placed> pl; Arabic::layoutLine(g, w / sc, pl); int ch = Arabic::cellH();
    for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i < pl.size(); i++) {
        unsigned char c = pl[i].c; if (c < 0x80 || !sTexAr) continue;
        SDL_Rect s = { Arabic::glyphX(c), pass == 0 ? 0 : ch, Arabic::glyphW(c), ch };
        SDL_Rect d = { left + pl[i].x * sc, y + sc, s.w * sc, s.h * sc };
        SDL_RenderCopy(sR, sTexAr, &s, &d);
    }
}

// ---------- drawing primitives ----------
static void spr(const UiRect& r, float cx, float cy, float w, float h) {
    SDL_Rect s = { r.x, r.y, r.w, r.h }; SDL_Rect d = { (int)(cx - w / 2), (int)(cy - h / 2), (int)w, (int)h };
    SDL_RenderCopy(sR, sTexUi, &s, &d);
}
static void panel(int x, int y, int w, int h, int us) {
    int b = 5 * us; const UiRect& p = ui::panel;
    int sx[4] = { p.x, p.x + 5, p.x + p.w - 5, p.x + p.w }; int sy[4] = { p.y, p.y + 5, p.y + p.h - 5, p.y + p.h };
    int dx[4] = { x, x + b, x + w - b, x + w }; int dy[4] = { y, y + b, y + h - b, y + h };
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
        SDL_Rect s = { sx[i], sy[j], sx[i + 1] - sx[i], sy[j + 1] - sy[j] };
        SDL_Rect d = { dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j] };
        SDL_RenderCopy(sR, sTexUi, &s, &d);
    }
}
static void fillRect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_SetRenderDrawBlendMode(sR, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(sR, r, g, b, a);
    SDL_Rect q = { x, y, w, h }; SDL_RenderFillRect(sR, &q);
}

static void drawControl(int c, bool down, bool selected) {
    Geo g = geo(c); const CtlInfo& ci = kCtl[c];
    if (ci.shape == SH_STICK) {
        spr(ui::stick, g.cx, g.cy, g.w, g.h);
        float kr = g.w * 0.19f; float R = g.w * 0.30f;
        spr(ui::knob, g.cx + sStickX * R, g.cy + sStickY * R, kr * 2.2f, kr * 2.2f);
    } else {
        const UiRect* plate = ci.shape == SH_ROUND ? (down ? &ui::round_dn : &ui::round) : (ci.shape == SH_PILL ? (down ? &ui::pill_dn : &ui::pill) : (down ? &ui::small_dn : &ui::small));
        spr(*plate, g.cx, g.cy, g.w, g.h);
        float is = (ci.shape == SH_ROUND ? g.w * 0.52f : g.h * 0.78f);
        if (ci.icon) spr(*ci.icon, g.cx, g.cy, is, is);
        if (ci.label) {
            int sc = 1; if (g.w > 110) sc = 2; if (g.w > 230) sc = 3;
            int lx = (int)(g.cx + g.w * (ci.shape == SH_ROUND ? 0.20f : 0.30f)), ly = (int)(g.cy - g.h * (ci.shape == SH_ROUND ? 0.46f : 0.52f));
            if (ci.shape == SH_ROUND) { lx = (int)(g.cx + g.w * 0.14f); ly = (int)(g.cy + g.h * 0.08f); }
            if (ci.shape == SH_PILL) { lx = (int)(g.cx + g.w * 0.20f); ly = (int)(g.cy - g.h * 0.45f); }
            std::string s(ci.label); drawStr(s, lx, ly, sc, A_LEFT);
        }
    }
    if (selected) {
        SDL_SetRenderDrawColor(sR, 255, 255, 255, 255);
        SDL_Rect q = { (int)(g.cx - g.w * 0.6f), (int)(g.cy - g.h * 0.6f), (int)(g.w * 1.2f), (int)(g.h * 1.2f) };
        SDL_RenderDrawRect(sR, &q);
    }
}

// ---------- main-screen decorations (Telegram / port credit / release) ----------
static SDL_Rect tgTitleRect() {
    const SDL_Rect& S = gView.safe; int sz = (int)(S.h * 0.17f); int m = (int)(S.h * 0.03f);
    SDL_Rect r = { S.x + m, S.y + m, sz, sz }; return r;
}
static int titleTextScale() { int u = usc() * 3 / 5; return u < 1 ? 1 : u; }
static void drawTitleDecor() {
    const SDL_Rect& S = gView.safe; int sc = titleTextScale(); int m = (int)(S.h * 0.03f);
    SDL_Rect r = tgTitleRect(); SDL_Rect s = { ui::tg.x, ui::tg.y, ui::tg.w, ui::tg.h };
    SDL_RenderCopy(sR, sTexUi, &s, &r);
    int ty = S.y + S.h - m - 16 * sc;
    drawEnglishStr("Port By: The Soim", S.x + m, ty, sc, A_LEFT);
    drawEnglishStr("Release: v1.0.0", S.x + S.w - m, ty, sc, A_RIGHT);
}

// ---------- settings UI ----------
struct Row { std::string key; int id; };
enum { R_LANG, R_TOUCH, R_EDIT, R_OPACITY, R_SIZE, R_VIB, R_SCREEN, R_FILTER, R_SWAP, R_FPS, R_AUTOHIDE, R_AUTOSAVE, R_CREDITS, R_CLOSE, R_COUNT };
static const char* kRowKey[R_COUNT] = { "Language", "Touch controls", "Edit controls", "Controls opacity", "Controls size", "Vibration",
    "Screen mode", "Image filter", "Swap A/B (gamepad)", "Show FPS", "Hide touch with gamepad", "Auto-save on exit", "Port credits", "Close" };

static std::string rowValue(int r) {
    char b[32];
    switch (r) {
        case R_LANG: return gSet.language == 0 ? "Automatic" : (gSet.language == 1 ? "English" : "AR_NATIVE");
        case R_TOUCH: return gSet.touchEnabled ? "ON" : "OFF";
        case R_OPACITY: snprintf(b, sizeof(b), "%d%%", gSet.opacity); return b;
        case R_SIZE: snprintf(b, sizeof(b), "%d%%", gSet.sizePct); return b;
        case R_VIB: return gSet.haptics ? "ON" : "OFF";
        case R_SCREEN: return gSet.scaleMode == 0 ? "Original 4:3" : (gSet.scaleMode == 1 ? "Stretch" : "Pixel perfect");
        case R_FILTER: return gSet.smooth ? "Smooth" : "Sharp";
        case R_SWAP: return gSet.swapAB ? "ON" : "OFF";
        case R_FPS: return gSet.showFps ? "ON" : "OFF";
        case R_AUTOHIDE: return gSet.autoHide ? "ON" : "OFF";
        case R_AUTOSAVE: return gSet.autoSave ? "ON" : "OFF";
        default: return "";
    }
}

static void activateRow(int r) {
    switch (r) {
        case R_LANG: gSet.language = (gSet.language + 1) % 3; break;
        case R_TOUCH: gSet.touchEnabled = !gSet.touchEnabled; break;
        case R_EDIT: sMode = M_EDIT; sSel = -1; break;
        case R_OPACITY: gSet.opacity += 10; if (gSet.opacity > 100) gSet.opacity = 20; break;
        case R_SIZE: gSet.sizePct += 10; if (gSet.sizePct > 160) gSet.sizePct = 60; break;
        case R_VIB: gSet.haptics = !gSet.haptics; break;
        case R_SCREEN: gSet.scaleMode = (gSet.scaleMode + 1) % 3; break;
        case R_FILTER: gSet.smooth = !gSet.smooth; break;
        case R_SWAP: gSet.swapAB = !gSet.swapAB; break;
        case R_FPS: gSet.showFps = !gSet.showFps; break;
        case R_AUTOHIDE: gSet.autoHide = !gSet.autoHide; break;
        case R_AUTOSAVE: gSet.autoSave = !gSet.autoSave; break;
        case R_CREDITS: sMode = M_CREDITS; sCreditsGuard = true; break;
        case R_CLOSE: sMode = M_NONE; settingsSave(); break;
    }
    if (r != R_CLOSE && r != R_EDIT && r != R_CREDITS) settingsSave();
}

struct PanelGeo { int x, y, w, h, us, rowH, top; };
static PanelGeo panelGeo() {
    const SDL_Rect& S = gView.safe; PanelGeo p;
    p.us = usc();
    p.w = (int)(S.w * 0.78f); p.h = (int)(S.h * 0.94f);
    p.x = S.x + (S.w - p.w) / 2; p.y = S.y + (S.h - p.h) / 2;
    int rows = R_COUNT + 1;
    while (true) {
        p.rowH = (p.h - 22 * p.us * 2 - 6 * p.us) / rows;
        if (p.rowH >= 17 * p.us || p.us <= 1) break;
        p.us--;
    }
    int maxRow = 20 * p.us; if (p.rowH > maxRow) p.rowH = maxRow;
    p.top = p.y + 18 * p.us + 8 * p.us;
    return p;
}


static void drawSettings() {
    const SDL_Rect& S = gView.safe;
    fillRect(0, 0, gView.winW, gView.winH, 0, 0, 20, 200);
    PanelGeo p = panelGeo(); panel(p.x, p.y, p.w, p.h, p.us);
    drawStr("SETTINGS", p.x + p.w / 2, p.y + 6 * p.us, p.us, A_CENTER);
    bool rtl = Arabic::enabled() && isArabic();
    int lx = p.x + 12 * p.us, rx = p.x + p.w - 12 * p.us;
    for (int r = 0; r < R_COUNT; r++) {
        int y = p.top + r * p.rowH;
        int ty = y + (p.rowH - 16 * p.us) / 2;
        if (r == sRow) fillRect(p.x + 6 * p.us, y, p.w - 12 * p.us, p.rowH, 255, 255, 255, 40);
        std::string key = kRowKey[r];
        std::string val = rowValue(r);
        if (rtl) {
            drawStr(key, rx, ty, p.us, A_RIGHT);
            if (val == "AR_NATIVE") drawArRaw(u8"\u0627\u0644\u0639\u0631\u0628\u064a\u0629", lx, ty, p.us, A_LEFT);
            else if (!val.empty()) drawStr(val, lx, ty, p.us, A_LEFT);
        } else {
            drawStr(key, lx, ty, p.us, A_LEFT);
            if (val == "AR_NATIVE") drawArRaw(u8"\u0627\u0644\u0639\u0631\u0628\u064a\u0629", rx, ty, p.us, A_RIGHT);
            else if (!val.empty()) drawStr(val, rx, ty, p.us, A_RIGHT);
        }
    }
    (void)S;
}

static void drawCredits() {
    fillRect(0, 0, gView.winW, gView.winH, 0, 0, 20, 220);
    PanelGeo p = panelGeo(); panel(p.x, p.y, p.w, p.h, p.us);
    int cx = p.x + p.w / 2, y = p.y + 6 * p.us;
    drawStr("PORT CREDITS", cx, y, p.us, A_CENTER);
    const char* lines[] = {
        "The Legend of Zelda: Time to Triumph",
        "Copyright 2007-2009 Vincent Jouillat",
        "",
        "Programming and team leader: Vincent Jouillat",
        "Script and translation: Lobaluz",
        "Graphics: Harvestland",
        "Illustrations: Raiden",
        "",
        "Android port: The Soim",
        "Code base: Vita and 3DS ports (littlebalup, nop90)",
        "Engine: SDL2 (image, mixer)",
        "",
        "Fan-made, non-commercial project.",
    };
    int ly = p.top + 4 * p.us;
    for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
        if (lines[i][0]) drawStr(lines[i], cx, ly, p.us, A_CENTER);
        ly += 13 * p.us;
    }
    drawStr("Back", cx, p.y + p.h - 18 * p.us, p.us, A_CENTER);
}

static const int EDIT_BAR_N = 4;
static SDL_Rect editBtn(int i) {
    const SDL_Rect& S = gView.safe; int h = (int)(S.h * 0.12f), w = (int)(h * 1.8f);
    int total = EDIT_BAR_N * w + (EDIT_BAR_N - 1) * (w / 6);
    SDL_Rect r = { S.x + (S.w - total) / 2 + i * (w + w / 6), S.y + S.h - h - 4, w, h }; return r;
}
static void drawEdit() {
    fillRect(0, 0, gView.winW, gView.winH, 0, 0, 20, 120);
    for (int c = 0; c < C_COUNT; c++) drawControl(c, false, c == sSel);
    const UiRect* ic[EDIT_BAR_N] = { &ui::i_minus, &ui::i_plus, &ui::i_reset, &ui::i_check };
    for (int i = 0; i < EDIT_BAR_N; i++) {
        SDL_Rect r = editBtn(i);
        SDL_Rect s = { ui::pill.x, ui::pill.y, ui::pill.w, ui::pill.h };
        SDL_RenderCopy(sR, sTexUi, &s, &r);
        float is = r.h * 0.8f; spr(*ic[i], r.x + r.w / 2.0f, r.y + r.h / 2.0f, is, is);
    }
    const SDL_Rect& S = gView.safe; int sc = usc();
    drawStr("Drag buttons to move them", S.x + S.w / 2, S.y + 6 * sc, sc, A_CENTER);
}

// ---------- events ----------
static void vib(int ms) { if (gSet.haptics) vibrate(ms); }

static void openSettings() { sMode = M_SETTINGS; sRow = 0; }

static void tapSettings(float px, float py) {
    PanelGeo p = panelGeo();
    if (px < p.x || px > p.x + p.w || py < p.y || py > p.y + p.h) { sMode = M_NONE; settingsSave(); return; }
    for (int r = 0; r < R_COUNT; r++) {
        int y = p.top + r * p.rowH;
        if (py >= y && py < y + p.rowH) { sRow = r; activateRow(r); vib(10); return; }
    }
}
static void tapCredits(float px, float py) {
    PanelGeo p = panelGeo();
    (void)p; (void)px; (void)py;
    sMode = M_SETTINGS;
}

static void editTap(float px, float py) {
    for (int i = 0; i < EDIT_BAR_N; i++) {
        SDL_Rect r = editBtn(i);
        if (px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h) {
            if (i == 0 && sSel >= 0) { gSet.bs[sSel] -= 0.1f; if (gSet.bs[sSel] < 0.5f) gSet.bs[sSel] = 0.5f; }
            if (i == 1 && sSel >= 0) { gSet.bs[sSel] += 0.1f; if (gSet.bs[sSel] > 2.0f) gSet.bs[sSel] = 2.0f; }
            if (i == 2) settingsDefaultLayout();
            if (i == 3) { sMode = M_SETTINGS; settingsSave(); }
            return;
        }
    }
}

bool overlayHandleEvent(const SDL_Event& e) {
    float W = (float)gView.winW, H = (float)gView.winH;
    if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_F2) { if (sMode == M_NONE) openSettings(); else { sMode = M_NONE; settingsSave(); } return true; }
    if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_MENU) { if (sMode == M_NONE) openSettings(); return true; }
    Uint32 t = e.type; SDL_FingerID id = 0; float x = 0, y = 0; bool down = false, up = false, move = false;
    if (t == SDL_FINGERDOWN) { id = e.tfinger.fingerId; x = e.tfinger.x * W; y = e.tfinger.y * H; down = true; }
    else if (t == SDL_FINGERUP) { id = e.tfinger.fingerId; x = e.tfinger.x * W; y = e.tfinger.y * H; up = true; }
    else if (t == SDL_FINGERMOTION) { id = e.tfinger.fingerId; x = e.tfinger.x * W; y = e.tfinger.y * H; move = true; }
    else if (t == SDL_MOUSEBUTTONDOWN && e.button.which != SDL_TOUCH_MOUSEID) { id = -1000; x = (float)e.button.x; y = (float)e.button.y; down = true; }
    else if (t == SDL_MOUSEBUTTONUP && e.button.which != SDL_TOUCH_MOUSEID) { id = -1000; x = (float)e.button.x; y = (float)e.button.y; up = true; }
    else if (t == SDL_MOUSEMOTION && e.motion.which != SDL_TOUCH_MOUSEID && (e.motion.state & SDL_BUTTON_LMASK)) { id = -1000; x = (float)e.motion.x; y = (float)e.motion.y; move = true; }
    else return false;
    if (t == SDL_MOUSEBUTTONDOWN || t == SDL_MOUSEBUTTONUP || t == SDL_MOUSEMOTION) {
        int ww, wh; SDL_GetRendererOutputSize(sR, &ww, &wh); int mw, mh; SDL_GetWindowSize(SDL_RenderGetWindow(sR), &mw, &mh);
        if (mw > 0 && mh > 0) { x = x * ww / mw; y = y * wh / mh; }
    }
    if (down) sHwActive = false;

    // Modal taps activate on pointer-down. overlayFrame clears transient pointers while
    // a modal is open, so waiting for pointer-up caused Android settings taps to vanish.
    if (sMode == M_SETTINGS) { if (down) tapSettings(x, y); return true; }
    if (sMode == M_CREDITS)  { if (down) tapCredits(x, y); return true; }
    if (sMode == M_EDIT) {
        if (down) {
            Finger f = { -1, x, y, x, y, false, 0 };
            for (int c = C_COUNT - 1; c >= 0; c--) if (hit(c, x, y)) { f.ctl = c; sSel = c; Geo g = geo(c); f.ox = g.cx - x; f.oy = g.cy - y; break; }
            sFingers[id] = f;
        } else if (move) {
            auto it = sFingers.find(id);
            if (it != sFingers.end() && it->second.ctl >= 0) {
                Finger& f = it->second; const SDL_Rect& S = gView.safe;
                float nx = (x + f.ox - S.x) / S.w, ny = (y + f.oy - S.y) / S.h;
                if (nx < 0.02f) nx = 0.02f; if (nx > 0.98f) nx = 0.98f; if (ny < 0.03f) ny = 0.03f; if (ny > 0.97f) ny = 0.97f;
                gSet.bx[f.ctl] = nx; gSet.by[f.ctl] = ny;
            }
        } else if (up) {
            auto it = sFingers.find(id);
            if (it != sFingers.end() && it->second.ctl < 0) editTap(x, y);
            sFingers.erase(id);
            settingsSave();
        }
        return true;
    }

    // gameplay mode
    if (down && ctx() == CTX_TITLE) {
        SDL_Rect tg = tgTitleRect();
        if (x >= tg.x && x <= tg.x + tg.w && y >= tg.y && y <= tg.y + tg.h) { vib(15); openTelegram(); return true; }
    }
    if (down) {
        Finger f = { -1, x, y, x, y, false, 0, SDL_GetTicks(), x, y, false };
        for (int c = C_COUNT - 1; c >= 0; c--) if (visibleCtl(c) && (touchVisible() || c == C_GEAR) && hit(c, x, y)) { f.ctl = c; break; }
        if (f.ctl == C_GEAR) { openSettings(); sFingers.erase(id); return true; }
        sFingers[id] = f;
        if (f.ctl >= 0) vib(12);
    } else if (move) {
        auto it = sFingers.find(id);
        if (it != sFingers.end()) {
            Finger& f = it->second; f.sx = x; f.sy = y;
            if (f.ctl < 0 && menuScreen()) {                       // swipe = D-Pad (menus)
                float dx = x - f.x0, dy = y - f.y0, th = 0.07f * (gView.winH < gView.winW ? gView.winH : gView.winW);
                if (fabsf(dx) > th || fabsf(dy) > th) {
                    if (fabsf(dx) > fabsf(dy)) sDirPulse[dx < 0 ? 0 : 1] = 5; else sDirPulse[dy < 0 ? 2 : 3] = 5;
                    f.x0 = x; f.y0 = y; f.gest = true; vib(6);
                }
            }
            if (f.ctl >= 0 && kCtl[f.ctl].shape != SH_STICK && !hit(f.ctl, x, y)) {
                f.ctl = -1;                                   // slide onto another button
                for (int c = C_COUNT - 1; c >= 0; c--) if (c != C_STICK && c != C_GEAR && visibleCtl(c) && hit(c, x, y)) { f.ctl = c; vib(8); break; }
            }
        }
    } else if (up) {
        auto it = sFingers.find(id);
        if (it != sFingers.end() && it->second.ctl < 0 && menuScreen() && !it->second.gest) {
            // tap on the picture = A (logo, intro, menus); long press = B (back)
            if (SDL_GetTicks() - it->second.t0 >= 550) sBackPulse = 6; else sTapPulse = 6;
        }
        sFingers.erase(id);
    }
    return true;
}

void overlayDebugTouch(int ctl, bool down) {   // host tests only: synthetic finger on a control
    Geo g = geo(ctl); SDL_Event e; memset(&e, 0, sizeof(e));
    e.type = down ? SDL_FINGERDOWN : SDL_FINGERUP; e.tfinger.fingerId = 77;
    e.tfinger.x = g.cx / gView.winW; e.tfinger.y = g.cy / gView.winH;
    overlayHandleEvent(e);
}

void overlayFrame() {
    PadState& tp = gTouchPad;
    memset(&tp, 0, sizeof(tp));
    memset(sPressed, 0, sizeof(sPressed));
    sStickX = sStickY = 0;
    // detect hardware pad activity
    bool any = false; for (int i = 0; i < B_COUNT; i++) { if (gHwPad.btn[i] && !sPrevHw[i]) any = true; sPrevHw[i] = gHwPad.btn[i]; }
    for (int a = 0; a < 4; a++) if (gHwPad.axis[a]) any = true;
    if (any) sHwActive = true;

    if (sMode == M_SETTINGS) {   // gamepad / keyboard navigation
        static bool pu = false, pd = false, pa = false, pb = false;
        bool u = gHwPad.btn[B_UP], d = gHwPad.btn[B_DOWN], a = gHwPad.btn[B_CROSS], b = gHwPad.btn[B_CIRCLE] || gHwPad.btn[B_START];
        if (u && !pu) { sRow = (sRow + R_COUNT - 1) % R_COUNT; }
        if (d && !pd) { sRow = (sRow + 1) % R_COUNT; }
        if (a && !pa) activateRow(sRow);
        if (b && !pb) { sMode = M_NONE; settingsSave(); }
        pu = u; pd = d; pa = a; pb = b;
    }
    if (sMode == M_CREDITS) {
        bool a = gHwPad.btn[B_CROSS] || gHwPad.btn[B_CIRCLE];
        if (!a) sCreditsGuard = false;
        else if (!sCreditsGuard) { sMode = M_SETTINGS; sCreditsGuard = true; }
    }
    if (sMode != M_NONE) {
        // Edit mode needs pointers to persist across frames for dragging controls.
        if (sMode != M_EDIT) { sFingers.clear(); sStickFinger = -1; }
        return;
    }
    if (!touchVisible()) { sFingers.clear(); return; }

    if (sTapPulse > 0) { sTapPulse--; tp.btn[B_CROSS] = true; }
    if (sBackPulse > 0) { sBackPulse--; tp.btn[B_CIRCLE] = true; }
    for (int d = 0; d < 4; d++) if (sDirPulse[d] > 0) { sDirPulse[d]--; tp.btn[d == 0 ? B_LEFT : d == 1 ? B_RIGHT : d == 2 ? B_UP : B_DOWN] = true; }
    int cx = ctx(); bool look = false;
    for (auto& kv : sFingers) if (kv.second.ctl == C_LOOK) look = true;
    for (auto& kv : sFingers) {
        Finger& f = kv.second; if (f.ctl < 0 || !visibleCtl(f.ctl)) continue;
        const CtlInfo& ci = kCtl[f.ctl];
        if (ci.shape == SH_STICK) {
            Geo g = geo(C_STICK); float R = g.w * 0.40f;
            float vx = (f.sx - g.cx) / R, vy = (f.sy - g.cy) / R; float len = sqrtf(vx * vx + vy * vy);
            if (len > 1) { vx /= len; vy /= len; len = 1; }
            sStickX = vx; sStickY = vy;
            const float th = 0.32f;
            bool l = vx < -th, r = vx > th, u = vy < -th, d = vy > th;
            if (cx == CTX_GAME) {
                int ax = look ? 2 : 0, ay = look ? 3 : 1;
                tp.axis[ax] = l ? -32767 : (r ? 32767 : 0); tp.axis[ay] = u ? -32767 : (d ? 32767 : 0);
            } else {
                tp.btn[B_LEFT] |= l; tp.btn[B_RIGHT] |= r; tp.btn[B_UP] |= u; tp.btn[B_DOWN] |= d;
            }
        } else if (ci.btn >= 0) { tp.btn[ci.btn] = true; sPressed[f.ctl] = true; }
        else if (f.ctl == C_LOOK) sPressed[C_LOOK] = true;
    }
    if (gSet.showFps) { Uint32 n = SDL_GetTicks(); sFpsN++; if (n - sFpsT >= 1000) { sFps = sFpsN; sFpsN = 0; sFpsT = n; } }
}

void overlayDraw(SDL_Renderer*) {
    if (!sTexUi) return;
    if (sMode == M_NONE && touchVisible()) {
        SDL_SetTextureAlphaMod(sTexUi, (Uint8)(gSet.opacity * 255 / 100));
        for (int c = 0; c < C_COUNT; c++) if (visibleCtl(c)) drawControl(c, sPressed[c], false);
        SDL_SetTextureAlphaMod(sTexUi, 255);
    }
    if (sMode == M_NONE && !touchVisible()) {
        // Keep a faint, tappable gear when controls are disabled or hidden by auto-hide.
        SDL_SetTextureAlphaMod(sTexUi, 90); Geo g = geo(C_GEAR); spr(ui::small, g.cx, g.cy, g.w, g.h); spr(ui::i_gear, g.cx, g.cy, g.h * 0.78f, g.h * 0.78f); SDL_SetTextureAlphaMod(sTexUi, 255);
    }
    if (sMode == M_NONE && ctx() == CTX_TITLE) drawTitleDecor();
    if (sMode == M_SETTINGS) drawSettings();
    else if (sMode == M_CREDITS) drawCredits();
    else if (sMode == M_EDIT) drawEdit();
    if (gSet.showFps) { char b[16]; snprintf(b, sizeof(b), "%d", sFps); drawStr(b, gView.safe.x + 4, gView.safe.y + 4, 1, A_LEFT); }
}
}
