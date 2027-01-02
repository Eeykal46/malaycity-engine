// C++17, tools/cef_check/android/cpp/page_app.cpp: app ujian halaman CEF Android. Langkah ujian: ../../phone_steps.h; skrin, jari dan papan kekunci:
// GameActivity.java di sini. Hasil: logcat, tag PAGECHECK.
#include "../../phone_steps.h"

#include <SDL_system.h>
#include <android/log.h>
#include <jni.h>

namespace
{
JavaVM *Vm;
jclass App;

JNIEnv *env()
{
    JNIEnv *e = nullptr;
    if (Vm->GetEnv((void **)&e, JNI_VERSION_1_6) != JNI_OK)
        Vm->AttachCurrentThread(&e, nullptr);
    return e;
}

jmethodID method(const char *name, const char *signature)
{
    return env()->GetStaticMethodID(App, name, signature);
}

void finish()
{
    if (!env()->ExceptionCheck())
        return;
    env()->ExceptionDescribe();
    env()->ExceptionClear();
}
}  // namespace

extern "C" void *SDL_AndroidGetJNIEnv(void)
{
    return env();
}

extern "C" void mc_log(const char *format, ...)
{
    va_list a;
    va_start(a, format);
    __android_log_vprint(ANDROID_LOG_INFO, "PAGECHECK", format, a);
    va_end(a);
}

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    env()->CallStaticVoidMethod(App, method("uiSend", "(Ljava/lang/String;Ljava/lang/String;)V"), env()->NewStringUTF(ev), env()->NewStringUTF(json));
    finish();
}

void write_line(const char *line)
{
    __android_log_write(ANDROID_LOG_INFO, "PAGECHECK", line);
}

Look look(double x, double y)
{
    Look out;
    const auto seen = (jintArray)env()->CallStaticObjectMethod(App, method("look", "(FF)[I"), (jfloat)x, (jfloat)y);
    finish();
    if (!seen)
        return out;
    jint v[4];
    env()->GetIntArrayRegion(seen, 0, 4, v);
    env()->DeleteLocalRef(seen);
    out.r = v[0];
    out.g = v[1];
    out.b = v[2];
    out.owner = v[3] == 2 ? "page" : v[3] == 1 ? "interface" : "game";
    return out;
}

void end_web_process()
{
    env()->CallStaticVoidMethod(App, method("endWebProcess", "()V"));
}

bool can_touch()
{
    return true;
}

void tap(double x, double y)
{
    env()->CallStaticVoidMethod(App, method("tap", "(FF)V"), (jfloat)x, (jfloat)y);
    finish();
}

void type_text(const char *text)
{
    env()->CallStaticVoidMethod(App, method("type", "(Ljava/lang/String;)V"), env()->NewStringUTF(text));
    finish();
}

void press_back()
{
    env()->CallStaticVoidMethod(App, method("back", "()V"));
    finish();
}

double keyboard_height()
{
    return env()->CallStaticFloatMethod(App, method("keyboardHeight", "()F"));
}

int game_taps()
{
    return env()->CallStaticIntMethod(App, method("gameTaps", "()I"));
}

bool sound_through_web_audio()
{
    return false;
}

void interface_script(const char *javascript)
{
    env()->CallStaticVoidMethod(App, method("interfaceScript", "(Ljava/lang/String;)V"), env()->NewStringUTF(javascript));
    finish();
}

std::string box()
{
    const auto text = (jstring)env()->CallStaticObjectMethod(App, method("box", "()Ljava/lang/String;"));
    finish();
    if (!text)
        return {};
    const char *const letters = env()->GetStringUTFChars(text, nullptr);
    const std::string out = letters;
    env()->ReleaseStringUTFChars(text, letters);
    env()->DeleteLocalRef(text);
    return out;
}

void answer_box(bool yes, const char *text)
{
    env()->CallStaticVoidMethod(App, method("answerBox", "(ZLjava/lang/String;)V"), (jboolean)yes, text ? env()->NewStringUTF(text) : nullptr);
    finish();
}

bool pick(const char *option)
{
    const bool good = env()->CallStaticBooleanMethod(App, method("pick", "(Ljava/lang/String;)Z"), env()->NewStringUTF(option));
    finish();
    return good;
}

void control(char key)
{
    env()->CallStaticVoidMethod(App, method("control", "(C)V"), (jchar)key);
    finish();
}

bool page_is_muted_inside()
{
    return env()->CallStaticBooleanMethod(App, method("mutedInside", "()Z"));
}

void screen_points(int &width, int &height)
{
    const auto size = (jintArray)env()->CallStaticObjectMethod(App, method("size", "()[I"));
    jint v[2];
    env()->GetIntArrayRegion(size, 0, 2, v);
    width = v[0];
    height = v[1];
}

static std::string words(JNIEnv *e, jstring text)
{
    const char *const letters = e->GetStringUTFChars(text, nullptr);
    const std::string out = letters;
    e->ReleaseStringUTFChars(text, letters);
    return out;
}

extern "C" JNIEXPORT void JNICALL Java_com_eeykal46_malaycity_Engine_uiReceive(JNIEnv *e, jclass, jstring event, jstring args)
{
    mc_ui_receive(words(e, event).c_str(), words(e, args).c_str());
}

extern "C" JNIEXPORT void JNICALL Java_com_eeykal46_malaycity_game_GameActivity_nativeTest(JNIEnv *e, jclass app, jstring site, jstring safe, jboolean again)
{
    e->GetJavaVM(&Vm);
    App = (jclass)e->NewGlobalRef(app);
    Site = words(e, site);
    SafeSite = OtherSafeSite = words(e, safe);
    OtherSafeSite.replace(OtherSafeSite.find("127.0.0.1"), 9, "localhost");
    Again = again;
    mc_malaycity_start(MC_PLATFORM_ANDROID, 1);
    std::thread([] {
        rest(5);
        test();
    }).detach();
}
