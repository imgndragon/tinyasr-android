package com.imgndragon.tinyasr

import java.io.Closeable
import java.io.File

class TinyAsrException(message: String) : RuntimeException(message)

data class LanguageDetection(
    val code: String,
    val probability: Float,
)

class TinyAsrModels private constructor(
    private var handle: Long,
) : Closeable {

    val chunkMs: Int
        get() = checkOpen().let(TinyAsrNative::nativeChunkMs)

    val languages: List<String>
        get() {
            val h = checkOpen()
            val count = TinyAsrNative.nativeLangCount(h)
            return buildList(count) {
                for (i in 0 until count) {
                    TinyAsrNative.nativeLang(h, i)?.let(::add)
                }
            }
        }

    fun setThreads(threads: Int) {
        TinyAsrNative.nativeSetThreads(checkOpen(), threads.coerceAtLeast(1))
    }

    fun setParaFile(paraFile: File?) {
        val err = arrayOfNulls<String>(1)
        val ok = TinyAsrNative.nativeSetParaFile(checkOpen(), paraFile?.absolutePath, err)
        if (!ok) {
            throw TinyAsrException(err[0] ?: "Failed to load paragraph model")
        }
    }

    fun openSession(
        language: String,
        beam: Int = 0,
        lowCpu: Boolean = false,
    ): TinyAsrSession {
        val err = arrayOfNulls<String>(1)
        val ptr = TinyAsrNative.nativeSessionNew(checkOpen(), language, beam, lowCpu, err)
        if (ptr == 0L) {
            throw TinyAsrException(err[0] ?: "Failed to create TinyASR session for '$language'")
        }
        return TinyAsrSession(ptr)
    }

    fun openFile(
        language: String,
        beam: Int = 0,
    ): TinyAsrFile {
        val err = arrayOfNulls<String>(1)
        val ptr = TinyAsrNative.nativeFileNew(checkOpen(), language, beam, err)
        if (ptr == 0L) {
            throw TinyAsrException(err[0] ?: "Failed to create TinyASR file decoder for '$language'")
        }
        return TinyAsrFile(ptr)
    }

    private fun checkOpen(): Long {
        val h = handle
        if (h == 0L) throw IllegalStateException("TinyAsrModels is already closed")
        return h
    }

    override fun close() {
        val h = handle
        if (h != 0L) {
            handle = 0L
            TinyAsrNative.nativeFree(h)
        }
    }

    companion object {
        fun apiVersion(): Int = TinyAsrNative.nativeVersion()

        fun loadFile(asrModel: File, vadModel: File): TinyAsrModels {
            val err = arrayOfNulls<String>(1)
            val ptr = TinyAsrNative.nativeLoadFile(asrModel.absolutePath, vadModel.absolutePath, err)
            if (ptr == 0L) {
                throw TinyAsrException(err[0] ?: "Failed to load TinyASR model files")
            }
            return TinyAsrModels(ptr)
        }
    }
}

class TinyAsrSession internal constructor(
    private var handle: Long,
) : Closeable {

    val language: String?
        get() = TinyAsrNative.nativeSessionLang(checkOpen())

    fun setContext(
        title: String? = null,
        description: String? = null,
        caption: String? = null,
        score: Float = 0f,
    ) {
        TinyAsrNative.nativeSessionSetContext(checkOpen(), title, description, caption, score)
    }

    /** Push mono 16 kHz float PCM in [-1, 1]. Returns JSON array of events. */
    fun push(pcm: FloatArray): String? = TinyAsrNative.nativeSessionPush(checkOpen(), pcm)

    /** Finalize the live session and return remaining JSON events. */
    fun finish(): String? = TinyAsrNative.nativeSessionFinish(checkOpen())

    private fun checkOpen(): Long {
        val h = handle
        if (h == 0L) throw IllegalStateException("TinyAsrSession is already closed")
        return h
    }

    override fun close() {
        val h = handle
        if (h != 0L) {
            handle = 0L
            TinyAsrNative.nativeSessionFree(h)
        }
    }
}

class TinyAsrFile internal constructor(
    private var handle: Long,
) : Closeable {

    val language: String?
        get() = TinyAsrNative.nativeFileLang(checkOpen())

    val progress: Float
        get() = TinyAsrNative.nativeFileProgress(checkOpen())

    val positionSeconds: Float
        get() = TinyAsrNative.nativeFilePosition(checkOpen())

    fun setContext(
        title: String? = null,
        description: String? = null,
        caption: String? = null,
        score: Float = 0f,
    ) {
        TinyAsrNative.nativeFileSetContext(checkOpen(), title, description, caption, score)
    }

    /** Push mono 16 kHz float PCM chunk in [-1, 1]. */
    fun push(pcm: FloatArray) {
        TinyAsrNative.nativeFilePush(checkOpen(), pcm)
    }

    fun finish() {
        TinyAsrNative.nativeFileFinish(checkOpen())
    }

    /** Returns the next ready JSON array of word objects, or null when more audio is needed. */
    fun next(): String? = TinyAsrNative.nativeFileNext(checkOpen())

    fun drainAll(): List<String> = buildList {
        while (true) {
            val chunk = next() ?: break
            add(chunk)
        }
    }

    private fun checkOpen(): Long {
        val h = handle
        if (h == 0L) throw IllegalStateException("TinyAsrFile is already closed")
        return h
    }

    override fun close() {
        val h = handle
        if (h != 0L) {
            handle = 0L
            TinyAsrNative.nativeFileFree(h)
        }
    }
}

class TinyLidModel private constructor(
    private var handle: Long,
) : Closeable {

    val languages: List<String>
        get() {
            val h = checkOpen()
            val count = TinyAsrNative.nativeLidNumLanguages(h)
            return buildList(count) {
                for (i in 0 until count) {
                    TinyAsrNative.nativeLidLanguage(h, i)?.let(::add)
                }
            }
        }

    fun setVad(vadBytes: ByteArray): Boolean = TinyAsrNative.nativeLidSetVad(checkOpen(), vadBytes) == 0

    fun setThreads(threads: Int) {
        TinyAsrNative.nativeLidSetThreads(checkOpen(), threads.coerceAtLeast(1))
    }

    fun detect(pcm16kMono: FloatArray, candidates: Collection<String>? = null): LanguageDetection? {
        val probOut = FloatArray(1)
        val csv = candidates?.takeIf { it.isNotEmpty() }?.joinToString(",")
        val code = TinyAsrNative.nativeLidDetect(checkOpen(), pcm16kMono, csv, probOut) ?: return null
        return LanguageDetection(code = code, probability = probOut[0])
    }

    private fun checkOpen(): Long {
        val h = handle
        if (h == 0L) throw IllegalStateException("TinyLidModel is already closed")
        return h
    }

    override fun close() {
        val h = handle
        if (h != 0L) {
            handle = 0L
            TinyAsrNative.nativeLidFree(h)
        }
    }

    companion object {
        fun load(modelBytes: ByteArray): TinyLidModel {
            val ptr = TinyAsrNative.nativeLidLoad(modelBytes)
            if (ptr == 0L) throw TinyAsrException("Failed to load tinylid model")
            return TinyLidModel(ptr)
        }
    }
}
