package com.infiniterealms.game

import android.app.Activity
import android.opengl.GLSurfaceView
import android.os.Build
import android.os.Bundle
import android.view.MotionEvent
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity : Activity() {
    private lateinit var glView: GLSurfaceView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        glView = object : GLSurfaceView(this) {
            override fun onTouchEvent(event: MotionEvent): Boolean {
                val action = event.actionMasked
                when (action) {
                    MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                        val idx = event.actionIndex
                        val id = event.getPointerId(idx)
                        val x = event.getX(idx)
                        val y = event.getY(idx)
                        queueEvent { NativeBridge.nativePointerDown(id, x, y) }
                    }
                    MotionEvent.ACTION_MOVE -> {
                        val count = event.pointerCount
                        val ids = IntArray(count)
                        val xs = FloatArray(count)
                        val ys = FloatArray(count)
                        for (i in 0 until count) {
                            ids[i] = event.getPointerId(i)
                            xs[i] = event.getX(i)
                            ys[i] = event.getY(i)
                        }
                        queueEvent {
                            for (i in 0 until count) {
                                NativeBridge.nativePointerMove(ids[i], xs[i], ys[i])
                            }
                        }
                    }
                    MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                        val idx = event.actionIndex
                        val id = event.getPointerId(idx)
                        val x = event.getX(idx)
                        val y = event.getY(idx)
                        queueEvent { NativeBridge.nativePointerUp(id, x, y) }
                    }
                    MotionEvent.ACTION_CANCEL -> {
                        val count = event.pointerCount
                        val ids = IntArray(count)
                        for (i in 0 until count) {
                            ids[i] = event.getPointerId(i)
                        }
                        queueEvent {
                            for (id in ids) {
                                NativeBridge.nativePointerUp(id, 0f, 0f)
                            }
                        }
                    }
                }
                return true
            }
        }

        glView.setEGLContextClientVersion(3)
        glView.preserveEGLContextOnPause = true
        glView.setRenderer(object : GLSurfaceView.Renderer {
            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                val dm = resources.displayMetrics
                NativeBridge.nativeInit(dm.widthPixels, dm.heightPixels)
            }

            override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                NativeBridge.nativeResize(width, height)
            }

            override fun onDrawFrame(gl: GL10?) {
                NativeBridge.nativeStepAndRender()
            }
        })
        glView.renderMode = GLSurfaceView.RENDERMODE_CONTINUOUSLY

        setContentView(glView)
        applyImmersiveFullscreen()
    }

    override fun onResume() {
        super.onResume()
        glView.onResume()
        applyImmersiveFullscreen()
    }

    override fun onPause() {
        glView.onPause()
        super.onPause()
    }

    override fun onDestroy() {
        glView.queueEvent { NativeBridge.nativeShutdown() }
        super.onDestroy()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) applyImmersiveFullscreen()
    }

    private fun applyImmersiveFullscreen() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            window.setDecorFitsSystemWindows(false)
            window.insetsController?.let { controller ->
                controller.hide(WindowInsets.Type.statusBars() or WindowInsets.Type.navigationBars())
                controller.systemBarsBehavior =
                    WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            }
        } else {
            @Suppress("DEPRECATION")
            window.decorView.systemUiVisibility = (
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    or View.SYSTEM_UI_FLAG_FULLSCREEN
                    or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    or View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                )
        }
    }
}
