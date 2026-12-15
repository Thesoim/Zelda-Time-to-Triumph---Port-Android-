#include <SDL.h>
#include <string>
#include <cstring>
#include "platform.h"
#ifdef __ANDROID__
#include <jni.h>
#endif

namespace z3t {

static int sInsets[4] = {0, 0, 0, 0};

#ifdef __ANDROID__
extern "C" JNIEXPORT void JNICALL Java_thesoim_zelda_timetotriumph_MainActivity_nativeSetInsets(JNIEnv*, jclass, jint l, jint t, jint r, jint b) {
    sInsets[0] = l; sInsets[1] = t; sInsets[2] = r; sInsets[3] = b;
}

static void callStaticVoid(const char* name, const char* sig, jint arg, bool hasArg) {
    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    if (!env || !act) return;
    jclass cls = env->GetObjectClass(act);
    jmethodID m = env->GetMethodID(cls, name, sig);
    if (m) { if (hasArg) env->CallVoidMethod(act, m, arg); else env->CallVoidMethod(act, m); }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls); env->DeleteLocalRef(act);
}
void openTelegram() { callStaticVoid("openTelegram", "()V", 0, false); }
void vibrate(int ms) { if (gSet.haptics) callStaticVoid("vibrateMs", "(I)V", ms, true); }
#else
void openTelegram() { SDL_Log("openTelegram: tg://resolve?domain=thesoim"); }
void vibrate(int) {}
#endif

std::string systemLanguage() {
    const char* e = getenv("Z3T_LANG");
    if (e) return e;
    SDL_Locale* loc = SDL_GetPreferredLocales();
    std::string r = "en";
    if (loc) { if (loc[0].language) r = loc[0].language; SDL_free(loc); }
    return r;
}

void getSafeInsets(int* l, int* t, int* r, int* b) {
    *l = sInsets[0]; *t = sInsets[1]; *r = sInsets[2]; *b = sInsets[3];
}
}
