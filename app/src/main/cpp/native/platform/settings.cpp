#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include "platform.h"

namespace z3t {
Settings gSet;
static const char* kFile = "data/save/z3t_android.cfg";

// button ids used by the overlay layout
// 0 stick 1 A 2 B 3 X 4 Y 5 L 6 R 7 START 8 SELECT 9 ITEMS 10 MONSTERS 11 FISH 12 BARTER 13 LOOK 14 GEAR
void settingsDefaultLayout() {
    struct D { float x, y, s; };
    static const D d[15] = {
        {0.13f, 0.72f, 1.0f},  // stick
        {0.90f, 0.78f, 1.0f},  // A
        {0.80f, 0.88f, 1.0f},  // B
        {0.80f, 0.66f, 1.0f},  // X
        {0.70f, 0.77f, 1.0f},  // Y
        {0.07f, 0.20f, 1.0f},  // L
        {0.93f, 0.20f, 1.0f},  // R
        {0.56f, 0.93f, 0.8f},  // START
        {0.44f, 0.93f, 0.8f},  // SELECT
        {0.93f, 0.40f, 0.8f},  // items
        {0.93f, 0.52f, 0.8f},  // monsters
        {0.07f, 0.40f, 0.8f},  // fish
        {0.07f, 0.52f, 0.8f},  // barter
        {0.27f, 0.90f, 0.8f},  // look
        {0.94f, 0.07f, 0.9f},  // gear (larger, upper-right)
    };
    for (int i = 0; i < 15; i++) { gSet.bx[i] = d[i].x; gSet.by[i] = d[i].y; gSet.bs[i] = d[i].s; }
    gSet.hasLayout = 1;
}

static void defaults() {
    gSet.language = 0; gSet.scaleMode = 0; gSet.smooth = 0; gSet.touchEnabled = 1;
    gSet.opacity = 70; gSet.sizePct = 100; gSet.haptics = 1; gSet.swapAB = 0; gSet.showFps = 0; gSet.autoHide = 1; gSet.autoSave = 1;
    settingsDefaultLayout();
    if (getenv("Z3T_TOUCH")) gSet.autoHide = 0;
}

void settingsLoad() {
    defaults();
    FILE* f = fopen(kFile, "r");
    if (!f) return;
    int configVersion = 0;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char k[48]; float v;
        if (sscanf(line, "%47[^=]=%f", k, &v) != 2) continue;
        std::string key(k);
        if (key == "uiVersion") configVersion = (int)v;
        else if (key == "language") gSet.language = (int)v; else if (key == "scaleMode") gSet.scaleMode = (int)v;
        else if (key == "smooth") gSet.smooth = (int)v; else if (key == "touchEnabled") gSet.touchEnabled = (int)v;
        else if (key == "opacity") gSet.opacity = (int)v; else if (key == "sizePct") gSet.sizePct = (int)v;
        else if (key == "haptics") gSet.haptics = (int)v; else if (key == "swapAB") gSet.swapAB = (int)v;
        else if (key == "showFps") gSet.showFps = (int)v; else if (key == "autoHide") gSet.autoHide = (int)v; else if (key == "autoSave") gSet.autoSave = (int)v;
        else if (key.size() > 2 && key[0] == 'b' && (key[1] == 'x' || key[1] == 'y' || key[1] == 's')) {
            int i = atoi(key.c_str() + 2);
            if (i >= 0 && i < 15) { if (key[1] == 'x') gSet.bx[i] = v; else if (key[1] == 'y') gSet.by[i] = v; else gSet.bs[i] = v; }
        }
    }
    fclose(f);
    // Older builds placed the gear at the top-center. Move that legacy default
    // to the upper-right while preserving any user-customized placement.
    if (gSet.bx[14] > 0.47f && gSet.bx[14] < 0.53f && gSet.by[14] > 0.04f && gSet.by[14] < 0.10f)
        gSet.bx[14] = 0.94f;
    if (configVersion < 3 && gSet.bs[14] < 0.7f) gSet.bs[14] = 0.9f;
    // Mode 3 belonged to the temporary reflected-background build; return those
    // existing installations to the original 4:3 presentation with black side bars.
    if (gSet.scaleMode == 3) gSet.scaleMode = 0;
    if (gSet.language < 0 || gSet.language > 2) gSet.language = 0;
    if (gSet.scaleMode < 0 || gSet.scaleMode > 2) gSet.scaleMode = 0;
    if (gSet.opacity < 20) gSet.opacity = 20; if (gSet.opacity > 100) gSet.opacity = 100;
    if (gSet.sizePct < 60) gSet.sizePct = 60; if (gSet.sizePct > 160) gSet.sizePct = 160;
}

void settingsSave() {
    FILE* f = fopen(kFile, "w");
    if (!f) return;
    fprintf(f, "uiVersion=3\nlanguage=%d\nscaleMode=%d\nsmooth=%d\ntouchEnabled=%d\nopacity=%d\nsizePct=%d\nhaptics=%d\nswapAB=%d\nshowFps=%d\nautoHide=%d\nautoSave=%d\n",
        gSet.language, gSet.scaleMode, gSet.smooth, gSet.touchEnabled, gSet.opacity, gSet.sizePct, gSet.haptics, gSet.swapAB, gSet.showFps, gSet.autoHide, gSet.autoSave);
    for (int i = 0; i < 15; i++) fprintf(f, "bx%d=%.4f\nby%d=%.4f\nbs%d=%.3f\n", i, gSet.bx[i], i, gSet.by[i], i, gSet.bs[i]);
    fclose(f);
}

int currentLanguage() {
    if (gSet.language == 1) return 1;
    if (gSet.language == 2) return 2;
    return systemLanguage() == "ar" ? 2 : 1;
}
bool isArabic() { return currentLanguage() == 2; }
}
