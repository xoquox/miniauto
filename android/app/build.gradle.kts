plugins { id("com.android.application"); id("org.jetbrains.kotlin.android") }
android {
    namespace = "de.xoquox.miniauto"
    compileSdk = 36
    defaultConfig {
        applicationId = "de.xoquox.miniauto"
        minSdk = 26
        targetSdk = 36
        versionCode = 5
        versionName = "0.4.0"
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    buildTypes {
        release { isMinifyEnabled = false }
    }
    lint { abortOnError = true }
}
kotlin { compilerOptions { jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17) } }
