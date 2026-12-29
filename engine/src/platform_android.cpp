#include <jni.h>
#include <time.h>

#include <exception>
#include <mutex>
#include <string>

#include "ir_engine.hpp"

namespace {

std::mutex g_mutex;
ir::InfiniteRealmsEngine g_engine;
std::string g_last_error;
std::string g_save_dir;
double g_last_time_sec = 0.0;
bool g_has_time = false;

double now_sec() {
    struct timespec ts {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) * 1e-9;
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeSetSaveDir(JNIEnv* env, jobject, jstring path) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!path) return;
    const char* utf = env->GetStringUTFChars(path, nullptr);
    if (utf) {
        g_save_dir = utf;
        g_engine.set_save_dir(g_save_dir);
        env->ReleaseStringUTFChars(path, utf);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeInit(JNIEnv*, jobject, jint width, jint height) {
    try {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_has_time = false;
        g_last_error.clear();
        if (!g_save_dir.empty()) {
            g_engine.set_save_dir(g_save_dir);
        }
        bool ok = g_engine.init(static_cast<int>(width), static_cast<int>(height));
        if (!ok) {
            g_last_error = g_engine.last_error().empty() ? "Engine init returned false" : g_engine.last_error();
        }
        return ok ? JNI_TRUE : JNI_FALSE;
    } catch (const std::exception& e) {
        g_last_error = std::string("C++ exception in nativeInit: ") + e.what();
        return JNI_FALSE;
    } catch (...) {
        g_last_error = "Unknown C++ exception in nativeInit";
        return JNI_FALSE;
    }
}

JNIEXPORT jstring JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeGetLastError(JNIEnv* env, jobject) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return env->NewStringUTF(g_last_error.c_str());
}

JNIEXPORT jboolean JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeSaveGame(JNIEnv*, jobject) {
    try {
        std::lock_guard<std::mutex> lock(g_mutex);
        return g_engine.save_game() ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        return JNI_FALSE;
    }
}

JNIEXPORT jboolean JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeConsumeHaptic(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_engine.consume_haptic_event() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeResize(JNIEnv*, jobject, jint width, jint height) {
    try {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_engine.resize(static_cast<int>(width), static_cast<int>(height));
    } catch (...) {
    }
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeStepAndRender(JNIEnv*, jobject) {
    try {
        std::lock_guard<std::mutex> lock(g_mutex);
        double t = now_sec();
        float dt = 1.0f / 60.0f;
        if (g_has_time) {
            dt = static_cast<float>(t - g_last_time_sec);
        }
        g_last_time_sec = t;
        g_has_time = true;
        g_engine.step(dt);
        g_engine.render();
    } catch (const std::exception& e) {
        g_last_error = std::string("C++ exception in render: ") + e.what();
    } catch (...) {
        g_last_error = "Unknown C++ exception in render";
    }
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativePointerDown(JNIEnv*, jobject, jint pointer_id, jfloat x, jfloat y) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_engine.on_pointer_down(static_cast<int>(pointer_id), static_cast<float>(x), static_cast<float>(y));
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativePointerMove(JNIEnv*, jobject, jint pointer_id, jfloat x, jfloat y) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_engine.on_pointer_move(static_cast<int>(pointer_id), static_cast<float>(x), static_cast<float>(y));
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativePointerUp(JNIEnv*, jobject, jint pointer_id, jfloat x, jfloat y) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_engine.on_pointer_up(static_cast<int>(pointer_id), static_cast<float>(x), static_cast<float>(y));
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeShutdown(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_engine.shutdown();
    g_has_time = false;
}

} // extern "C"
