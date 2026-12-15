<p align="center">
  <img src="assets/cover-art.png" alt="Zelda: Time to Triumph cover artwork" width="820" />
</p>

<h1 align="center">Zelda: Time to Triumph — Android Port</h1>

<p align="center">
  <img src="assets/zelda-android-banner.svg" alt="Zelda: Time to Triumph Android adventure port" width="100%" />
</p>

<p align="center"><strong>Android fan port by The Soim</strong> · Version 1.0.0 · Package <code>thesoim.zelda.timetotriumph</code></p>

<p align="center"><a href="https://github.com/Thesoim/Zelda-Time-to-Triumph---Port-Android-/releases"><strong>DOWNLOAD THE LATEST RELEASE</strong></a></p>

## About the Game

Zelda: Time to Triumph is an Android port of Vincent Jouillat’s original adventure game. The project brings the original game to Android with an on-screen touch interface, external game-controller support, configurable controls, and platform-specific behavior. The original game engine, artwork, audio, and gameplay are preserved; Android-specific features are implemented in the platform layer.

The port is designed for Android phones and tablets and includes support for arm64-v8a and armeabi-v7a devices, as well as x86_64 emulators. The minimum supported Android version is Android 5.0 (API 21). In-game text supports English and Arabic, with the language selected from the device settings or changed in the game options.

## Screenshots

<p align="center"><img src="assets/screenshots/gameplay-1.png" alt="Gameplay scene with Android touch controls" width="820" /></p>
<p align="center"><img src="assets/screenshots/gameplay-2.png" alt="Exploration gameplay with the on-screen control layout" width="820" /></p>
<p align="center"><img src="assets/screenshots/gameplay-3.png" alt="Adjustable touch controls over a gameplay scene" width="820" /></p>

## Controls

Touch controls support simultaneous movement and action input. The on-screen left stick moves Link. The A button confirms, picks up objects, opens menus, or advances text. B interacts with signs and objects. X uses the sword, while Y uses the selected item. L opens the map and holding R makes Link run.

The item bag, monster log, fish log, and trading items are available from the corresponding on-screen buttons. The right stick or a touch-and-drag gesture lets the player look around. Start opens the save or exit menu, and Select opens help. Holding L and R together transforms Link into Oni Link.

SDL GameController support includes Xbox, PlayStation, Switch, 8BitDo, and compatible generic controllers. The interface recognizes controllers automatically, hides touch controls while a controller is in use, and can restore them after a touch. Touch buttons appear during gameplay and can be repositioned and resized in the in-game control editor.

## Installation

Open the [Releases page](https://github.com/Thesoim/Zelda-Time-to-Triumph---Port-Android-/releases) and download the APK attached to the latest published release. Enable installation from the selected source when Android prompts you, then open the downloaded APK to install it.

If no release is listed yet, use the build instructions below or wait for an APK to be attached to a GitHub Release. The Releases link always points to the repository’s release downloads.

## Build from Source

The project uses Gradle, Android NDK, CMake, and SDL2. Build requirements are JDK 17, Android SDK 34, NDK 26.1.10909125, and CMake 3.22.1. Install these components through Android Studio’s SDK Manager, then run `./gradlew assembleDebug` to build a debug APK or `./gradlew assembleRelease` to build the release variant.

The generated APK files are written to `app/build/outputs/apk/`. The release variant currently uses the Android debug signing key for convenient local installation and is not configured as a Play Store signing setup. A GitHub Actions workflow is included to build the release APK and upload it as a workflow artifact. The APK has not been built or tested on a physical Android device as part of this source package.

## Save Data and Settings

The game retains its original three-slot save system. When the app moves to the background during gameplay, progress is saved automatically to the current slot; this behavior can be disabled in the settings. Save data is stored in the app’s private files directory.

Touch-button positions, button scale, overall control size, transparency, vibration, and related preferences can be adjusted in the game settings. Touch controls are hidden automatically when a game controller is active.

## Project Structure

`app/src/main/java/` contains the Android activity and SDL Android integration. `app/src/main/cpp/` contains the native game, SDL libraries, compatibility layer, and touch-control overlay. `app/src/main/assets/data/` contains the game data and language assets. `tools/` contains project utilities and the Linux host-build script.

## Credits and Rights

The original game was created by Vincent Jouillat, with contributions to the original release by Lobalùz, Harvestland, and Raiden. This Android adaptation builds on prior community platform ports, including the PlayStation Vita port by littlebalup and the Nintendo 3DS port by nop90. These contributors are credited for their respective upstream work and are not represented as Android-port developers.

The Android port is maintained by [The Soim](https://t.me/thesoim), who adapted the project for Android and implemented the mobile platform layer, including touch controls, controller support, Android settings, and Arabic-language support. This is an independent, non-commercial fan project and is not affiliated with or endorsed by Nintendo or the original creators. All rights to the original game and its assets remain with their respective owners. See [`LICENSE-ORIGINAL-GAME.txt`](LICENSE-ORIGINAL-GAME.txt) for the original project’s rights notice.

The project also includes SDL2, SDL2_image, SDL2_mixer, libxmp, stb, and Noto Sans Arabic components under their respective licenses.
