// C++, platform/android/cpp/mc_android_jni.cpp, Android armeabi-v7a + arm64-v8a.
// Jambatan Java <-> enjin (kelas com.eeykal46.malaycity.Engine). Teks lalu sebagai bait UTF-8 sebenar (byte[]), bukan String JNI:
// NewStringUTF / GetStringUTFChars guna UTF-8 ubah suai Java dan rosakkan emoji dalam chat atau nama.
#include "mc_android.h"
#include "mc_audio.h"
#include "mc_files.h"
#include "mc_launcher.h"
#include "mc_microphone.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <SDL_system.h>
#include <android/asset_manager_jni.h>
#include <jni.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <string>

namespace
{
jclass Engine;  // rujukan global
jmethodID UiInstall, UiSend, UiShow, SetFps, AudioOpened, MicrophonePermission, MicrophoneAsk, MicrophoneOpen, MicrophoneClose, MicrophoneTested,
    PlaybackStart, PlaybackPosition, PlaybackStop, Quit, Restart;
bool HasMicrophone;
std::atomic<int> MaxHz{60};
std::atomic<float> SideInset{0.0f};

// Env untuk thread semasa; thread enjin dilekatkan sekali, dan SDL tanggalkannya bila thread tamat
JNIEnv *Env()
{
    return Engine ? (JNIEnv *)SDL_AndroidGetJNIEnv() : nullptr;
}

void CheckException(JNIEnv *env, const char *what)
{
    if (!env->ExceptionCheck())
        return;
    env->ExceptionDescribe();
    env->ExceptionClear();
    mc_log("[MC-AND] Java %s failed (see the lines above)", what);
}

std::string Text(JNIEnv *env, jbyteArray bytes)
{
    std::string out;
    if (bytes)
    {
        out.resize((size_t)env->GetArrayLength(bytes));
        if (!out.empty())
            env->GetByteArrayRegion(bytes, 0, (jsize)out.size(), (jbyte *)&out[0]);
    }
    return out;
}

jbyteArray Bytes(JNIEnv *env, const char *text)
{
    const jsize n = (jsize)strlen(text);
    jbyteArray out = env->NewByteArray(n);
    if (out)
        env->SetByteArrayRegion(out, 0, n, (const jbyte *)text);
    return out;
}

void CallVoid(jmethodID method, const char *what)
{
    if (JNIEnv *env = Env())
    {
        env->CallStaticVoidMethod(Engine, method);
        CheckException(env, what);
    }
}

void CallInt(jmethodID method, const char *what, int value)
{
    if (JNIEnv *env = Env())
    {
        env->CallStaticVoidMethod(Engine, method, (jint)value);
        CheckException(env, what);
    }
}
}  // namespace

// ---- enjin -> Java

extern "C" void mc_android_ui_install(void)
{
    CallVoid(UiInstall, "uiInstall");
}

extern "C" void mc_android_request_fps(int fps)
{
    CallInt(SetFps, "setFps", fps);
}

extern "C" int mc_android_screen_hz(void)
{
    return MaxHz;
}

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    JNIEnv *env = ev && json ? Env() : nullptr;
    if (!env)
        return;
    jbyteArray e = Bytes(env, ev), j = Bytes(env, json);
    if (e && j)
        env->CallStaticVoidMethod(Engine, UiSend, e, j);
    CheckException(env, "uiSend");
    env->DeleteLocalRef(e);
    env->DeleteLocalRef(j);
}

extern "C" void mc_ui_show(int visible)
{
    CallInt(UiShow, "uiShow", visible != 0);
}

extern "C" float mc_samp_platform_side_inset(void)
{
    return SideInset;
}

extern "C" void mc_audio_device_opened(void)
{
    CallVoid(AudioOpened, "audioOpened");
}

extern "C" int mc_microphone_present(void)
{
    return HasMicrophone;
}

extern "C" int mc_microphone_permission(void)
{
    if (!HasMicrophone)
        return MC_MICROPHONE_NONE;
    JNIEnv *env = Env();
    if (!env)
        return MC_MICROPHONE_NOT_ASKED;
    const jint answer = env->CallStaticIntMethod(Engine, MicrophonePermission);
    CheckException(env, "microphonePermission");
    return answer >= MC_MICROPHONE_NOT_ASKED && answer <= MC_MICROPHONE_ALLOWED ? answer : MC_MICROPHONE_NOT_ASKED;
}

extern "C" void mc_microphone_ask(void)
{
    CallVoid(MicrophoneAsk, "microphoneAsk");
}

extern "C" int mc_microphone_device_open(void)
{
    JNIEnv *env = Env();
    const bool open = env && env->CallStaticBooleanMethod(Engine, MicrophoneOpen);
    if (env)
        CheckException(env, "microphoneOpen");
    return open;
}

extern "C" void mc_microphone_device_close(void)
{
    CallVoid(MicrophoneClose, "microphoneClose");
}

extern "C" int mc_microphone_playback_start(const short *samples, int count)
{
    JNIEnv *env = Env();
    if (!env)
        return 0;
    bool playing = false;
    if (jshortArray copy = env->NewShortArray(count))
    {
        env->SetShortArrayRegion(copy, 0, count, samples);
        playing = env->CallStaticBooleanMethod(Engine, PlaybackStart, copy);
        env->DeleteLocalRef(copy);
    }
    CheckException(env, "playbackStart");
    return playing;
}

extern "C" int mc_microphone_playback_position(void)
{
    JNIEnv *env = Env();
    const jint played = env ? env->CallStaticIntMethod(Engine, PlaybackPosition) : 0;
    if (env)
        CheckException(env, "playbackPosition");
    return played;
}

extern "C" void mc_microphone_playback_stop(void)
{
    CallVoid(PlaybackStop, "playbackStop");
}

extern "C" void mc_android_quit(void)
{
    CallVoid(Quit, "quit");
    // Java buang app dari senarai terbaru dan tamatkan proses; kalau ia tak sempat, tamatkan sendiri
    sleep(3);
    _exit(0);
}

extern "C" void mc_android_restart(const char *message)
{
    if (JNIEnv *env = Env())
    {
        jbyteArray m = Bytes(env, message ? message : "");
        env->CallStaticVoidMethod(Engine, Restart, m);
        CheckException(env, "restart");
        env->DeleteLocalRef(m);
        for (;;)
            pause();  // Java tunjuk mesej, buka launcher, kemudian tamatkan proses ni
    }
    _exit(1);
}

// ---- Java -> enjin

#define MC_JNI(result, name) extern "C" JNIEXPORT result JNICALL Java_com_eeykal46_malaycity_Engine_##name

// Sekali, sebelum apa-apa lagi: fail dalam APK, log.txt, pengesan crash
MC_JNI(void, nativeStart)(JNIEnv *env, jclass cls, jobject assets, jbyteArray folder, jboolean microphone)
{
    if (Engine)
        return;
    UiInstall = env->GetStaticMethodID(cls, "uiInstall", "()V");
    UiSend = env->GetStaticMethodID(cls, "uiSend", "([B[B)V");
    UiShow = env->GetStaticMethodID(cls, "uiShow", "(I)V");
    SetFps = env->GetStaticMethodID(cls, "setFps", "(I)V");
    AudioOpened = env->GetStaticMethodID(cls, "audioOpened", "()V");
    MicrophonePermission = env->GetStaticMethodID(cls, "microphonePermission", "()I");
    MicrophoneAsk = env->GetStaticMethodID(cls, "microphoneAsk", "()V");
    MicrophoneOpen = env->GetStaticMethodID(cls, "microphoneOpen", "()Z");
    MicrophoneClose = env->GetStaticMethodID(cls, "microphoneClose", "()V");
    MicrophoneTested = env->GetStaticMethodID(cls, "microphoneTested", "(II)V");
    PlaybackStart = env->GetStaticMethodID(cls, "playbackStart", "([S)Z");
    PlaybackPosition = env->GetStaticMethodID(cls, "playbackPosition", "()I");
    PlaybackStop = env->GetStaticMethodID(cls, "playbackStop", "()V");
    Quit = env->GetStaticMethodID(cls, "quit", "()V");
    Restart = env->GetStaticMethodID(cls, "restart", "([B)V");
    if (env->ExceptionCheck())
        return;  // kaedah hilang dari Engine.java: ralat Java keluar terus
    Engine = (jclass)env->NewGlobalRef(cls);
    HasMicrophone = microphone;
    mc_android_set_assets(AAssetManager_fromJava(env, env->NewGlobalRef(assets)));
    static const mc_files_package package = {mc_android_asset_size, mc_android_asset_open};
    mc_files_set_package(&package);
    mc_log_start(Text(env, folder).c_str());
}

MC_JNI(void, nativeLog)(JNIEnv *env, jclass, jbyteArray line)
{
    mc_log_text(Text(env, line).c_str());
}

MC_JNI(void, nativeCrash)(JNIEnv *env, jclass, jbyteArray text)
{
    mc_log_crash_text(Text(env, text).c_str());
}

MC_JNI(jint, nativeConfigGet)(JNIEnv *env, jclass, jbyteArray path, jbyteArray key, jint missing)
{
    return mc_samp_config_get(Text(env, path).c_str(), Text(env, key).c_str(), missing);
}

MC_JNI(jboolean, nativeConfigSet)(JNIEnv *env, jclass, jbyteArray path, jbyteArray key, jint value)
{
    return mc_samp_config_set(Text(env, path).c_str(), Text(env, key).c_str(), value) != 0;
}

// PLAY: hasil launcher dalam memori sahaja (host, port dan kata laluan tak ditulis ke mana-mana), kemudian semak data.
// null = enjin boleh mula, kalau tak mesej untuk pemain.
MC_JNI(jbyteArray, nativePlay)
(JNIEnv *env, jclass, jbyteArray folder, jbyteArray name, jbyteArray host, jint port, jbyteArray password, jbyteArray version,
 jboolean samp, jbyteArray address)
{
    mc_launcher_save(Text(env, folder).c_str(), Text(env, name).c_str(), Text(env, host).c_str(), port,
                     Text(env, password).c_str(), Text(env, version).c_str(), samp);
    mc_launcher_save_address(Text(env, address).c_str());
    const char *missing = mc_android_prepare();
    return missing ? Bytes(env, missing) : nullptr;
}

MC_JNI(jboolean, nativeSampActive)(JNIEnv *, jclass)
{
    return mc_launcher_samp() != 0;
}

MC_JNI(void, nativeUiReceive)(JNIEnv *env, jclass, jbyteArray ev, jbyteArray args)
{
    mc_ui_receive(Text(env, ev).c_str(), Text(env, args).c_str());
}

MC_JNI(void, nativeMicrophoneSamples)(JNIEnv *env, jclass, jshortArray samples, jint count)
{
    jshort part[960];
    for (jint at = 0, n; at < count; at += n)
    {
        n = std::min<jint>(count - at, 960);
        env->GetShortArrayRegion(samples, at, n, part);
        mc_microphone_samples(part, n);
    }
}

MC_JNI(void, nativeMicrophoneTest)(JNIEnv *, jclass, jint volume)
{
    const auto report = [](void *, int state, int level) {
        if (JNIEnv *env = Env())
        {
            env->CallStaticVoidMethod(Engine, MicrophoneTested, (jint)state, (jint)level);
            CheckException(env, "microphoneTested");
        }
    };
    mc_microphone_test_start(volume, report, nullptr);
}

MC_JNI(void, nativeMicrophoneTestStop)(JNIEnv *, jclass, jboolean wait)
{
    mc_microphone_test_stop(wait);
}

MC_JNI(void, nativeScreen)(JNIEnv *, jclass, jint hz, jfloat side)
{
    MaxHz = hz >= 30 ? hz : 60;
    SideInset = side > 0.0f && side < 0.4f ? side : 0.0f;
}
