// C++, platform/android/cpp/mc_android_web.cpp, Android armeabi-v7a + arm64-v8a.
// Jambatan antara sistem cef (source/malaycity, mc_web.h) dan halaman WebView (Java: web/WebPages.java). Teks lalu sebagai bait UTF-8,
// macam mc_android_jni.cpp.
#include "mc_system.h"
#include "mc_web.h"

#include <SDL_system.h>
#include <jni.h>

#include <cstring>
#include <string>

namespace
{
jclass Pages;  // rujukan global
jmethodID Command;
}  // namespace

extern "C" void mc_web_command(int command, int page, int value, const char *text)
{
    JNIEnv *env = Pages ? (JNIEnv *)SDL_AndroidGetJNIEnv() : nullptr;
    if (!env)
        return;
    jbyteArray bytes = nullptr;
    if (text)
    {
        const jsize size = (jsize)strlen(text);
        bytes = env->NewByteArray(size);
        if (bytes)
            env->SetByteArrayRegion(bytes, 0, size, (const jbyte *)text);
    }
    env->CallStaticVoidMethod(Pages, Command, (jint)command, (jint)page, (jint)value, bytes);
    if (env->ExceptionCheck())
    {
        env->ExceptionDescribe();
        env->ExceptionClear();
        mc_log("[MC-AND] Java WebPages.command failed (see the lines above)");
    }
    if (bytes)
        env->DeleteLocalRef(bytes);
}

#define MC_JNI(result, name) extern "C" JNIEXPORT result JNICALL Java_com_eeykal46_malaycity_web_WebPages_##name

MC_JNI(void, nativeStart)(JNIEnv *env, jclass cls)
{
    if (Pages)
        return;
    Command = env->GetStaticMethodID(cls, "command", "(III[B)V");
    if (Command)
        Pages = (jclass)env->NewGlobalRef(cls);
}

MC_JNI(void, nativeLoaded)(JNIEnv *, jclass, jint page, jint status)
{
    mc_web_loaded(page, status);
}

MC_JNI(void, nativeSaid)(JNIEnv *env, jclass, jint page, jbyteArray message)
{
    std::string text((size_t)env->GetArrayLength(message), '\0');
    if (!text.empty())
        env->GetByteArrayRegion(message, 0, (jsize)text.size(), (jbyte *)&text[0]);
    mc_web_said(page, text.c_str());
}
