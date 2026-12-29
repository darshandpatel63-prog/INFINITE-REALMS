plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

val irNdkVersion: String = System.getenv("IR_NDK_VERSION") ?: "27.2.12479018"

android {
    namespace = "com.infiniterealms.game"
    compileSdk = 35
    ndkVersion = irNdkVersion

    defaultConfig {
        applicationId = "com.infiniterealms.game"
        minSdk = 24
        targetSdk = 35
        versionCode = 4
        versionName = "0.3.0-native-g3-detailed"

        ndk {
            abiFilters += listOf("arm64-v8a")
        }

        externalNativeBuild {
            cmake {
                cppFlags("-std=c++20")
                arguments(
                    "-DANDROID_STL=c++_static",
                    "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON",
                    "-DIR_BUILD_DESKTOP=OFF",
                    "-DIR_BUILD_TESTS=OFF"
                )
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../../engine/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    buildTypes {
        debug {
            isMinifyEnabled = false
            isDebuggable = true
        }
        release {
            isMinifyEnabled = false
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }
}
