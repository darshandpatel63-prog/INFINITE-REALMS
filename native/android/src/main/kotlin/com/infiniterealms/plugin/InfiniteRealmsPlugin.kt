package com.infiniterealms.plugin

import android.os.Build
import org.godotengine.godot.Godot
import org.godotengine.godot.plugin.GodotPlugin
import org.godotengine.godot.plugin.UsedByGodot

/**
 * Minimal Phase 0 Task 0.6 Kotlin Android adapter.
 * No login, ads, billing, or gameplay rules live here.
 */
class InfiniteRealmsPlugin(godot: Godot) : GodotPlugin(godot) {
    override fun getPluginName(): String = "InfiniteRealmsAndroid"

    @UsedByGodot
    fun ping(): String = "ANDROID_KOTLIN_OK api=${Build.VERSION.SDK_INT}"
}
