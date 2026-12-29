package com.infiniterealms.game

object NativeBridge {
    init {
        System.loadLibrary("infinite_realms_core")
        System.loadLibrary("ir_engine")
    }

    external fun nativeInit(width: Int, height: Int): Boolean
    external fun nativeResize(width: Int, height: Int)
    external fun nativeStepAndRender()
    external fun nativePointerDown(pointerId: Int, x: Float, y: Float)
    external fun nativePointerMove(pointerId: Int, x: Float, y: Float)
    external fun nativePointerUp(pointerId: Int, x: Float, y: Float)
    external fun nativeShutdown()
}
