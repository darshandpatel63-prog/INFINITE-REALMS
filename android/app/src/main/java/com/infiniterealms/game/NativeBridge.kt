package com.infiniterealms.game

object NativeBridge {
    @Volatile
    private var loaded: Boolean = false

    @Synchronized
    fun ensureLoaded() {
        if (loaded) return
        System.loadLibrary("infinite_realms_core")
        System.loadLibrary("ir_engine")
        loaded = true
    }

    fun isLoaded(): Boolean = loaded

    external fun nativeSetSaveDir(path: String)
    external fun nativeInit(width: Int, height: Int): Boolean
    external fun nativeGetLastError(): String
    external fun nativeSaveGame(): Boolean
    external fun nativeConsumeHaptic(): Boolean
    external fun nativeResize(width: Int, height: Int)
    external fun nativeStepAndRender()
    external fun nativePointerDown(pointerId: Int, x: Float, y: Float)
    external fun nativePointerMove(pointerId: Int, x: Float, y: Float)
    external fun nativePointerUp(pointerId: Int, x: Float, y: Float)
    external fun nativeShutdown()
}
