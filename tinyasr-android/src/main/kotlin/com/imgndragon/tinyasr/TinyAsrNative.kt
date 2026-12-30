package com.imgndragon.tinyasr

internal object TinyAsrNative {
    init {
        System.loadLibrary("tinyasr")
        System.loadLibrary("tinyasr_jni")
    }

    external fun nativeVersion(): Int
    external fun nativeLoadFile(asrPath: String, vadPath: String, outErr: Array<String?>): Long
    external fun nativeSetParaFile(modelsPtr: Long, paraPath: String?, outErr: Array<String?>): Boolean
    external fun nativeSetThreads(modelsPtr: Long, threads: Int)
    external fun nativeFree(modelsPtr: Long)
    external fun nativeChunkMs(modelsPtr: Long): Int
    external fun nativeLangCount(modelsPtr: Long): Int
    external fun nativeLang(modelsPtr: Long, index: Int): String?

    external fun nativeSessionNew(
        modelsPtr: Long,
        lang: String,
        beam: Int,
        lowCpu: Boolean,
        outErr: Array<String?>,
    ): Long

    external fun nativeSessionPush(sessionPtr: Long, pcm: FloatArray): String?
    external fun nativeSessionFinish(sessionPtr: Long): String?
    external fun nativeSessionLang(sessionPtr: Long): String?
    external fun nativeSessionSetContext(
        sessionPtr: Long,
        title: String?,
        description: String?,
        caption: String?,
        score: Float,
    )

    external fun nativeSessionFree(sessionPtr: Long)

    external fun nativeFileNew(
        modelsPtr: Long,
        lang: String,
        beam: Int,
        outErr: Array<String?>,
    ): Long

    external fun nativeFileSetContext(
        filePtr: Long,
        title: String?,
        description: String?,
        caption: String?,
        score: Float,
    )

    external fun nativeFilePush(filePtr: Long, pcm: FloatArray)
    external fun nativeFileFinish(filePtr: Long)
    external fun nativeFileLang(filePtr: Long): String?
    external fun nativeFileNext(filePtr: Long): String?
    external fun nativeFileProgress(filePtr: Long): Float
    external fun nativeFilePosition(filePtr: Long): Float
    external fun nativeFileFree(filePtr: Long)

    external fun nativeLidLoad(modelBytes: ByteArray): Long
    external fun nativeLidSetVad(lidPtr: Long, vadBytes: ByteArray): Int
    external fun nativeLidSetThreads(lidPtr: Long, threads: Int)
    external fun nativeLidNumLanguages(lidPtr: Long): Int
    external fun nativeLidLanguage(lidPtr: Long, index: Int): String?
    external fun nativeLidDetect(
        lidPtr: Long,
        pcm: FloatArray,
        candidates: String?,
        outProb: FloatArray,
    ): String?

    external fun nativeLidFree(lidPtr: Long)
}
