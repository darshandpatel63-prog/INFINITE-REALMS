package com.infiniterealms.game

import android.app.Activity
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.opengl.GLSurfaceView
import android.os.Build
import android.os.Bundle
import android.util.Log
import android.view.Gravity
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import android.widget.Button
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import javax.microedition.khronos.egl.EGL10
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.egl.EGLDisplay
import javax.microedition.khronos.opengles.GL10

class MainActivity : Activity() {
    companion object {
        private const val TAG = "InfiniteRealms"
    }

    private lateinit var rootLayout: FrameLayout
    private lateinit var splashOverlay: LinearLayout
    private lateinit var splashStatus: TextView
    private var glView: GLSurfaceView? = null
    private var errorShown = false
    @Volatile
    private var engineReady = false
    @Volatile
    private var glInfo = "unknown"

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        // Never die silently: catch any unexpected crash and show diagnostics on screen.
        val previousHandler = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, throwable ->
            Log.e(TAG, "Uncaught exception on thread=${thread.name}", throwable)
            if (!isFinishing && !isDestroyed && !errorShown) {
                runOnUiThread {
                    showDiagnosticError("Crash on thread ${thread.name}", throwable)
                }
            } else {
                previousHandler?.uncaughtException(thread, throwable)
            }
        }

        try {
            window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        } catch (t: Throwable) {
            Log.w(TAG, "FLAG_KEEP_SCREEN_ON skipped", t)
        }

        rootLayout = FrameLayout(this).apply {
            setBackgroundColor(Color.parseColor("#0B192C"))
        }

        // Instant native splash overlay visible from frame 0.
        splashOverlay = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setBackgroundColor(Color.parseColor("#0B192C"))
            setPadding(48, 48, 48, 48)
        }
        val titleView = TextView(this).apply {
            text = "INFINITE REALMS"
            setTextColor(Color.parseColor("#EAF6FF"))
            textSize = 32f
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
        }
        val subtitleView = TextView(this).apply {
            text = "VARUNA-MINOR  |  ASTER SYSTEM"
            setTextColor(Color.parseColor("#6BCBFF"))
            textSize = 14f
            gravity = Gravity.CENTER
            setPadding(0, 12, 0, 28)
        }
        splashStatus = TextView(this).apply {
            text = "Loading native 3D engine..."
            setTextColor(Color.parseColor("#B5D8F2"))
            textSize = 14f
            gravity = Gravity.CENTER
        }
        splashOverlay.addView(titleView)
        splashOverlay.addView(subtitleView)
        splashOverlay.addView(splashStatus)

        setContentView(rootLayout)
        rootLayout.addView(
            splashOverlay,
            FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        )

        // Defer immersive fullscreen until decorView is attached (prevents Android 11+ NPE).
        window.decorView.post { applyImmersiveFullscreen() }

        // Load native libraries safely BEFORE attaching GLSurfaceView so errors show immediately.
        try {
            NativeBridge.ensureLoaded()
            NativeBridge.nativeSetSaveDir(filesDir.absolutePath)
            splashStatus.text = "Initializing OpenGL ES 3.0..."
        } catch (t: Throwable) {
            Log.e(TAG, "NativeBridge.ensureLoaded failed", t)
            showDiagnosticError("Failed to load native libraries", t)
            return
        }

        try {
            val view = createGlView()
            glView = view
            // Put GLSurfaceView behind splashOverlay until first frame succeeds.
            rootLayout.addView(
                view,
                0,
                FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.MATCH_PARENT
                )
            )
        } catch (t: Throwable) {
            Log.e(TAG, "GLSurfaceView setup failed", t)
            showDiagnosticError("Failed to initialize OpenGL view", t)
        }
    }

    private fun createGlView(): GLSurfaceView {
        val view = object : GLSurfaceView(this) {
            override fun onTouchEvent(event: MotionEvent): Boolean {
                if (!engineReady || errorShown) return true
                try {
                    when (event.actionMasked) {
                        MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                            val idx = event.actionIndex
                            val id = event.getPointerId(idx)
                            val x = event.getX(idx)
                            val y = event.getY(idx)
                            queueEvent {
                                if (engineReady) NativeBridge.nativePointerDown(id, x, y)
                            }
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
                                if (engineReady) {
                                    for (i in 0 until count) {
                                        NativeBridge.nativePointerMove(ids[i], xs[i], ys[i])
                                    }
                                }
                            }
                        }
                        MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                            val idx = event.actionIndex
                            val id = event.getPointerId(idx)
                            val x = event.getX(idx)
                            val y = event.getY(idx)
                            queueEvent {
                                if (engineReady) NativeBridge.nativePointerUp(id, x, y)
                            }
                        }
                        MotionEvent.ACTION_CANCEL -> {
                            val count = event.pointerCount
                            val ids = IntArray(count)
                            for (i in 0 until count) ids[i] = event.getPointerId(i)
                            queueEvent {
                                if (engineReady) {
                                    for (id in ids) NativeBridge.nativePointerUp(id, 0f, 0f)
                                }
                            }
                        }
                    }
                } catch (t: Throwable) {
                    Log.e(TAG, "onTouchEvent error", t)
                }
                return true
            }
        }

        view.setEGLContextClientVersion(3)
        view.setEGLConfigChooser(SafeEglConfigChooser())
        view.preserveEGLContextOnPause = true
        view.setRenderer(object : GLSurfaceView.Renderer {
            private var firstFrameDone = false

            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                try {
                    val renderer = gl?.glGetString(GL10.GL_RENDERER) ?: "unknown"
                    val version = gl?.glGetString(GL10.GL_VERSION) ?: "unknown"
                    glInfo = "$version | $renderer"
                    Log.i(TAG, "EGL surface created: $glInfo")

                    val w = if (view.width > 0) view.width else resources.displayMetrics.widthPixels
                    val h = if (view.height > 0) view.height else resources.displayMetrics.heightPixels
                    val ok = NativeBridge.nativeInit(w, h)
                    if (!ok) {
                        val detail = try {
                            NativeBridge.nativeGetLastError()
                        } catch (t: Throwable) {
                            t.message ?: "unknown"
                        }
                        engineReady = false
                        runOnUiThread {
                            showDiagnosticError(
                                "3D Engine init failed",
                                RuntimeException(if (detail.isBlank()) "nativeInit returned false" else detail)
                            )
                        }
                    } else {
                        engineReady = true
                        firstFrameDone = false
                    }
                } catch (t: Throwable) {
                    engineReady = false
                    Log.e(TAG, "onSurfaceCreated failed", t)
                    runOnUiThread {
                        showDiagnosticError("onSurfaceCreated failed", t)
                    }
                }
            }

            override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                if (!engineReady || errorShown) return
                try {
                    NativeBridge.nativeResize(width, height)
                } catch (t: Throwable) {
                    Log.e(TAG, "onSurfaceChanged failed", t)
                }
            }

            override fun onDrawFrame(gl: GL10?) {
                if (!engineReady || errorShown) return
                try {
                    NativeBridge.nativeStepAndRender()
                    if (NativeBridge.nativeConsumeHaptic()) {
                        runOnUiThread {
                            try {
                                view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
                            } catch (_: Throwable) {
                            }
                        }
                    }
                    if (!firstFrameDone) {
                        firstFrameDone = true
                        runOnUiThread {
                            if (!errorShown) {
                                splashOverlay.visibility = View.GONE
                            }
                        }
                    }
                } catch (t: Throwable) {
                    engineReady = false
                    Log.e(TAG, "onDrawFrame failed", t)
                    runOnUiThread {
                        showDiagnosticError("Render loop error", t)
                    }
                }
            }
        })
        view.renderMode = GLSurfaceView.RENDERMODE_CONTINUOUSLY
        return view
    }

    private class SafeEglConfigChooser : GLSurfaceView.EGLConfigChooser {
        override fun chooseConfig(egl: EGL10, display: EGLDisplay): EGLConfig {
            val eglOpenGlEs2Bit = 4
            val candidates = arrayOf(
                intArrayOf(
                    EGL10.EGL_RED_SIZE, 8,
                    EGL10.EGL_GREEN_SIZE, 8,
                    EGL10.EGL_BLUE_SIZE, 8,
                    EGL10.EGL_ALPHA_SIZE, 8,
                    EGL10.EGL_DEPTH_SIZE, 24,
                    EGL10.EGL_STENCIL_SIZE, 0,
                    EGL10.EGL_RENDERABLE_TYPE, eglOpenGlEs2Bit,
                    EGL10.EGL_NONE
                ),
                intArrayOf(
                    EGL10.EGL_RED_SIZE, 8,
                    EGL10.EGL_GREEN_SIZE, 8,
                    EGL10.EGL_BLUE_SIZE, 8,
                    EGL10.EGL_ALPHA_SIZE, 8,
                    EGL10.EGL_DEPTH_SIZE, 16,
                    EGL10.EGL_STENCIL_SIZE, 0,
                    EGL10.EGL_RENDERABLE_TYPE, eglOpenGlEs2Bit,
                    EGL10.EGL_NONE
                ),
                intArrayOf(
                    EGL10.EGL_RED_SIZE, 5,
                    EGL10.EGL_GREEN_SIZE, 6,
                    EGL10.EGL_BLUE_SIZE, 5,
                    EGL10.EGL_DEPTH_SIZE, 16,
                    EGL10.EGL_RENDERABLE_TYPE, eglOpenGlEs2Bit,
                    EGL10.EGL_NONE
                ),
                intArrayOf(
                    EGL10.EGL_RENDERABLE_TYPE, eglOpenGlEs2Bit,
                    EGL10.EGL_NONE
                )
            )
            val numConfig = IntArray(1)
            val configs = arrayOfNulls<EGLConfig>(1)
            for (spec in candidates) {
                if (egl.eglChooseConfig(display, spec, configs, 1, numConfig) &&
                    numConfig[0] > 0 && configs[0] != null
                ) {
                    return configs[0]!!
                }
            }
            throw RuntimeException("No compatible OpenGL ES EGLConfig found on this device")
        }
    }

    private fun showDiagnosticError(title: String, throwable: Throwable) {
        if (errorShown) return
        errorShown = true
        engineReady = false
        try {
            glView?.onPause()
            glView?.visibility = View.GONE
        } catch (_: Throwable) {
        }

        val abis = Build.SUPPORTED_ABIS.joinToString(",")
        val report = buildString {
            appendLine("INFINITE REALMS — Startup Error")
            appendLine("Reason: $title")
            appendLine("Device: ${Build.MANUFACTURER} ${Build.MODEL}")
            appendLine("Android: ${Build.VERSION.RELEASE} (SDK ${Build.VERSION.SDK_INT})")
            appendLine("ABIs: $abis")
            appendLine("GL: $glInfo")
            appendLine()
            appendLine(Log.getStackTraceString(throwable))
        }

        val box = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.parseColor("#1A0D12"))
            setPadding(36, 36, 36, 36)
        }
        val header = TextView(this).apply {
            text = "Startup Error — Please share this screenshot"
            setTextColor(Color.parseColor("#FF7A8A"))
            textSize = 18f
            typeface = Typeface.DEFAULT_BOLD
            setPadding(0, 0, 0, 16)
        }
        val copyBtn = Button(this).apply {
            text = "COPY ERROR REPORT"
            setOnClickListener {
                try {
                    val cm = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
                    cm.setPrimaryClip(ClipData.newPlainText("InfiniteRealmsError", report))
                    Toast.makeText(this@MainActivity, "Copied error report", Toast.LENGTH_SHORT).show()
                } catch (_: Throwable) {
                }
            }
        }
        val scroll = ScrollView(this)
        val details = TextView(this).apply {
            text = report
            setTextColor(Color.parseColor("#FFE8EB"))
            textSize = 12f
            typeface = Typeface.MONOSPACE
            setPadding(0, 16, 0, 16)
        }
        scroll.addView(details)

        box.addView(header)
        box.addView(copyBtn)
        box.addView(
            scroll,
            LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f
            )
        )

        splashOverlay.visibility = View.GONE
        rootLayout.addView(
            box,
            FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        )
    }

    override fun onResume() {
        super.onResume()
        try {
            glView?.onResume()
        } catch (t: Throwable) {
            Log.e(TAG, "onResume glView error", t)
        }
        window.decorView.post { applyImmersiveFullscreen() }
    }

    override fun onPause() {
        if (NativeBridge.isLoaded() && engineReady) {
            try {
                NativeBridge.nativeSaveGame()
            } catch (t: Throwable) {
                Log.w(TAG, "Auto-save on pause failed", t)
            }
        }
        try {
            glView?.onPause()
        } catch (t: Throwable) {
            Log.e(TAG, "onPause glView error", t)
        }
        super.onPause()
    }

    override fun onDestroy() {
        if (NativeBridge.isLoaded() && engineReady) {
            try {
                glView?.queueEvent {
                    try {
                        NativeBridge.nativeShutdown()
                    } catch (_: Throwable) {
                    }
                }
            } catch (_: Throwable) {
            }
        }
        super.onDestroy()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) {
            window.decorView.post { applyImmersiveFullscreen() }
        }
    }

    private fun applyImmersiveFullscreen() {
        try {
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
        } catch (t: Throwable) {
            Log.w(TAG, "applyImmersiveFullscreen skipped", t)
        }
    }
}
