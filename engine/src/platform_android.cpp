#include <jni.h>
#include <time.h>

#include <mutex>

#include "ir_engine.hpp"

namespace {

std::mutex g_mutex;
ir::InfiniteRealmsEngine g_engine;
double g_last_time_sec = 0.0;
bool g_has_time = false;

double now_sec() {
    struct timespec ts {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) * 1e-9;
}

} // namespace

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeInit(JNIEnv*, jobject, jint width, jint height) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_has_time = false;
    return g_engine.init(static_cast<int>(width), static_cast<int>(height)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeResize(JNIEnv*, jobject, jint width, jint height) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_engine.resize(static_cast<int>(width), static_cast<int>(height));
}

JNIEXPORT void JNICALL
Java_com_infiniterealms_game_NativeBridge_nativeStepAndRender(JNIEnv*, jobject) {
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
