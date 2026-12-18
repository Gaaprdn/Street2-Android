// The options menu's update check: on Android Street2Activity asks GitHub and shows the answer in a dialog of its
// own; a PC build is built from source, so the releases page opens in the browser
#ifdef __ANDROID__
#include <jni.h>
#endif

#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>

namespace host {

#ifdef __ANDROID__
// a no-argument void method of the activity; any thread, SDL attaches it to the VM
static void CallActivity(const char* name) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (!env || !activity) return;
    jclass cls = env->GetObjectClass(activity);
    jmethodID m = env->GetMethodID(cls, name, "()V");
    if (m) env->CallVoidMethod(activity, m);
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}

// vibrate(ms, amplitude) of the activity; ms 0 stops it
void Vibrate(int ms, int amplitude) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (!env || !activity) return;
    jclass cls = env->GetObjectClass(activity);
    jmethodID m = env->GetMethodID(cls, "vibrate", "(II)V");
    if (m) env->CallVoidMethod(activity, m, jint(ms), jint(amplitude));
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}

void CheckForUpdates() { CallActivity("checkForUpdates"); }
void ReportBug() { CallActivity("reportBug"); }
void PickThemeAttack() { CallActivity("pickThemeAttack"); }  // 0.2.7: THEME CUSTOM, the gallery picker
void PickThemeDefend() { CallActivity("pickThemeDefend"); }
void PickThemeDpad() { CallActivity("pickThemeDpad"); }
void DownloadThemeExample() { CallActivity("downloadThemeExample"); }  // the three example pictures into Downloads
void GameStuck(bool stuck) { CallActivity(stuck ? "gameStuck" : "gameUnstuck"); }
#else
void CheckForUpdates() {}  // no update page
void ReportBug() {}        // no report on a PC build
void PickThemeAttack() {}  // no gallery picker on a PC build (put cl_*.png and cld_*.png in custom_theme/ by hand)
void PickThemeDefend() {}
void PickThemeDpad() {}  // (cl_dpad.png too)
void DownloadThemeExample() {}
void GameStuck(bool) {}
void Vibrate(int, int) {}
#endif

}  // namespace host
