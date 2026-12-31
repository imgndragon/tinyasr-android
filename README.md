# tinyasr-android

Prebuilt Android AAR and clean Kotlin wrapper for Telegram's **TinyASR** (Apache 2.0): fast, fully offline speech recognition for 75 languages plus spoken language identification (`tinylid`).

Designed so Android apps can drop in offline speech-to-text **without installing Rust, NDK, or CMake** on their dev machine.

## Credits & License
* Core ASR & LID engine: **[dkaraush/tinyasr](https://github.com/dkaraush/tinyasr)** (Apache License 2.0)
* Quantized INT4 model weights & Silero VAD: **[TelegramMessenger/TinyASR](https://huggingface.co/TelegramMessenger/TinyASR)** (Apache License 2.0)
* This Android wrapper & JNI bridge: **Apache License 2.0**

## Supported ABIs
* `arm64-v8a` (modern physical Android devices)
* `x86_64` (Android emulators)
* Both `libtinyasr.so` and `libtinyasr_jni.so` are compiled in GitHub Actions with **16 KB ELF page alignment** for Google Play Android 15+ compatibility.

## Installation (JitPack)
Add JitPack to `settings.gradle.kts`:
```kotlin
dependencyResolutionManagement {
    repositories {
        google()
        mavenCentral()
        maven("https://jitpack.io")
    }
}
```

Add the dependency to your app's `build.gradle.kts`:
```kotlin
dependencies {
    implementation("com.github.imgndragon:tinyasr-android:v0.1.1")
}
```

Or download the `.aar` directly from the **Releases** page and place it in `app/libs/`.

## Model Files
Models are NOT bundled inside the AAR to keep the library tiny (~1.4 MB). Download the `.tzf` / `.tzf.gz` language packs (uncompress `.gz` before loading with `loadFile`), `silero_vad.onnx`, and optional `tinylid.bin` from [TelegramMessenger/TinyASR](https://huggingface.co/TelegramMessenger/TinyASR) or your own CDN.

Audio input must be **mono float PCM at 16 kHz** in range `[-1f, 1f]`.

## Quick Usage (Kotlin)

### Live streaming session
```kotlin
val models = TinyAsrModels.loadFile(asrModelFile, vadModelFile)
models.setThreads(2)

models.openSession(language = "en").use { session ->
    val eventsJson = session.push(pcmChunk) // JSON array of commit / partial / eou events
    val finalJson = session.finish()
}

models.close()
```

### Chunked file transcription (constant low RAM)
```kotlin
models.openFile(language = "en", beam = 4).use { decoder ->
    for (chunk in pcmChunks) {
        decoder.push(chunk)
        val readyWordsJsonList = decoder.drainAll() // JSON arrays of {"text","start","end"}
    }
    decoder.finish()
    val tailWordsJsonList = decoder.drainAll()
}
```

### Auto language detection (`tinylid`)
```kotlin
val lid = TinyLidModel.load(tinylidBytes)
lid.setVad(vadBytes)
val detected = lid.detect(pcm16kMono, candidates = listOf("en", "id", "es"))
// detected?.code, detected?.probability
lid.close()
```

## Reproducibility
Every `.so` binary is built transparently from source via GitHub Actions:
* `libtinyasr.so`: built from [`imgndragon/tinyasr`](https://github.com/imgndragon/tinyasr) (fork of `dkaraush/tinyasr`)
* `libtinyasr_jni.so`: compiled from [`native/tinyasr_jni.c`](native/tinyasr_jni.c) in [`.github/workflows/build-aar.yml`](.github/workflows/build-aar.yml)
