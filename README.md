# FS2-Android

Unofficial Android port of **FIFA Street 2 (Xbox)**. The project recompiles the Xbox game code for Android and uses a Vulkan renderer, Android input, and an in-app settings interface.

> **Release status — 0.1.0 (Final):** the source package and release workflow are prepared, but this README does not claim that this exact release APK has passed a full build or on-device test. See **Testing status** below and the GitHub Actions run attached to the release.

## Requirements

### Minimum requirements

- Android 10 (API 29) or newer.
- 64-bit ARM device (`arm64-v8a`).
- Vulkan 1.1-capable GPU and driver.
- Your own legally obtained FIFA Street 2 Xbox game image. Game data is not included in this repository or APK.
- Enough free storage for the app and game files.

### Known test device

- Google Pixel 7a — Tensor G2 / Mali-G710.

The device is listed as a target/reference device, not as proof that this particular 0.1.0 release has passed a complete test. Compatibility with other devices depends on their Vulkan driver and performance.

## Installation

1. Download `FIFAStreet2-0.1.0.apk` from **Releases**.
2. Install the APK. If Android blocks installation, allow installation from the browser/file manager you used.
3. Open the app and follow its on-screen instructions for locating the game files.
4. Use your own game image; do not download copyrighted game data from this repository.

## Updating

- Install a newer APK over the existing app; do not uninstall first.
- In-place updates require the same Android application ID and the same release-signing certificate as the installed version.
- Keep the release keystore safe. Replacing or losing it can prevent future in-place updates.
- If Android reports a signature or package conflict, stop and check the installed APK's signing certificate. Do not uninstall until you have confirmed that your app data is backed up.

## Included application changes

The source changelog records the following application work leading into this release package. These are source-level changes; individual features still require verification on a built APK and real device.

- **Graphics settings simplified:** the graphics panel was reduced to core display and performance controls.
- **Resolution controls:** `RESOLUTION` and `UPSCALE RESOLUTION` are mutually exclusive. Available levels include Original, 480p, 540p, 720p, 1080p, 1440p, and Native (subject to device display size).
- **Upscaling path:** the project includes a lightweight neural-network upscaler, with a fallback path if its shader cannot be created.
- **Android frame pacing:** Android uses FIFO presentation; the Android game frame-rate behavior is currently limited to 60 FPS.
- **Touch controls:** touch input supports menu navigation and in-match controls; menu/pause navigation uses the directional pad and on-screen action areas.
- **Settings interface:** the settings panel uses a plain ImGui font and a transparent panel background so the game remains visible around it.

For the detailed, chronological record, see [`CHANGELOG.md`](CHANGELOG.md). Known limitations and unresolved issues are tracked in [`CATATAN_BUG.md`](CATATAN_BUG.md), when included in the source archive.

## Testing status

Do not interpret a successful ZIP extraction or a successful workflow start as a successful app build. A release is considered ready for use only after:

1. GitHub Actions completes the Gradle/NDK build successfully.
2. The produced APK passes Android APK signature verification.
3. The APK installs on a clean Android 10+ ARM64 device with Vulkan 1.1.
4. A test update installs over the previous signed build without uninstalling.
5. The app launches, locates the user's game files, enters gameplay, and exercises touch/menu/settings/audio/rendering.

The README and changelog should be updated with the actual device model, Android version, test date, and pass/fail results after those tests are performed.

## Build from this repository

The source project is provided as one ZIP file in the repository root. You do **not** need to extract it manually on GitHub.

1. Keep exactly one source `.zip` file in the repository root.
2. Configure the repository Actions secrets required by `.github/workflows/build.yml`: `XBE_KEY`, `KEYSTORE64`, `KEYSTORE_PASSWORD`, `KEY_ALIAS`, and `KEY_PASSWORD`.
3. Keep the encrypted game image at `ci/default.xbe.enc`. The plaintext game image must not be committed.
4. Run **Actions → Build and Release → Run workflow** to build and upload an Actions artifact. A manual run does not publish a GitHub Release.
5. To publish a release, push a version tag such as `v0.1.0`. The tag-triggered workflow builds the APK and attaches it to the GitHub Release.

Never commit the keystore, keystore passwords, plaintext game image, or other secrets to the repository.

## Release policy

- Version tag format: `vMAJOR.MINOR.PATCH` (for example, `v0.1.0`).
- GitHub Release is created only by a successful tag-triggered workflow (`v*`).
- Manual workflow runs are for build verification and Actions artifacts; they do not publish a release.
- APK updates must retain the same application ID and release-signing key.

## Legal

This is an unofficial, community-made project and is not affiliated with or endorsed by EA or the original rights holders. FIFA Street 2 and related trademarks are the property of their respective owners. No copyrighted game image is distributed by this repository. Use game files that you are legally entitled to use.
