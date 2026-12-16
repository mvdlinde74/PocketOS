# PocketOS Android native — first-light candidate

Builds the original PocketOS Core, Silk and twelve built-in applications from the canonical source manifest using the Android NDK. Java owns only the SurfaceView, lifecycle and touch transport; native C++ renders RGB565. No WebView, WASM, SDL or replacement launcher. This initial target uses direct Core boot and the local Android presenter, not ATUM/RAITH qualification. No audio, storage, network or sensor capability is advertised.

JDK 17, Gradle 8.9, Android SDK 35, NDK 27.2.12479018, CMake 3.22.1:

    cd src/platform/android
    gradle :app:assembleDebug

Install app/build/outputs/apk/debug/app-debug.apk, or download the PocketOS-Android-native artifact from a successful Android native APK workflow. Universal debug APK (ARM64 + x86-64); no permissions. Verify SHA256SUMS after extraction. Debug signing keys may vary by CI runner; do not uninstall an existing build without backing up required data.

Physical acceptance: launch and inspect Silk and Launcher, tap HELLO and return HOME, verify four corners and swipe, background/foreground, close and reopen. Observe CORE INIT PASS and FIRST RGB565 FRAME PASS via adb logcat -s PocketOSNative. Native build and real-device acceptance are separate gates. Surface recreation currently cold-boots Core; state persistence, audio, SPECTACLE, RIDDIM, ATUM and RAITH integration are later gates.

The Android SDK setup and RGBA8888 native surface presentation follow the existing [ATUM-Ports Android Spectacle implementation](https://github.com/vincentteuben/atum-ports/tree/main/targets/android). Core pixels remain RGB565; only the Android compositor boundary converts them. RAITH-Ports main currently lists Android as planned. This is not yet a claim that the independent RAITH kernel is integrated into PocketOS.
