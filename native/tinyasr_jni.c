#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "include/tinyasr.h"
#include "include/tinylid.h"

static void set_out_string(JNIEnv *env, jobjectArray out_err, const char *msg) {
    if (out_err == NULL || (*env)->GetArrayLength(env, out_err) < 1) {
        return;
    }
    jstring jmsg = (*env)->NewStringUTF(env, msg ? msg : "");
    (*env)->SetObjectArrayElement(env, out_err, 0, jmsg);
    (*env)->DeleteLocalRef(env, jmsg);
}

static jstring new_nullable_utf(JNIEnv *env, const char *s) {
    return s != NULL ? (*env)->NewStringUTF(env, s) : NULL;
}

static const char *get_nullable_utf(JNIEnv *env, jstring js) {
    return js != NULL ? (*env)->GetStringUTFChars(env, js, NULL) : NULL;
}

static void release_nullable_utf(JNIEnv *env, jstring js, const char *cs) {
    if (js != NULL && cs != NULL) {
        (*env)->ReleaseStringUTFChars(env, js, cs);
    }
}

/* ---- Core / tinyasr_models ---- */

JNIEXPORT jint JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeVersion(JNIEnv *env, jclass clazz) {
    (void)env;
    (void)clazz;
    return (jint)tinyasr_version();
}

JNIEXPORT jlong JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLoadFile(
    JNIEnv *env, jclass clazz, jstring asr_path, jstring vad_path, jobjectArray out_err
) {
    (void)clazz;
    const char *c_asr = get_nullable_utf(env, asr_path);
    const char *c_vad = get_nullable_utf(env, vad_path);
    char err[512] = {0};

    tinyasr_models *m = tinyasr_load_file(c_asr, c_vad, err, sizeof(err));
    if (m == NULL) {
        set_out_string(env, out_err, err[0] ? err : "tinyasr_load_file failed");
    }

    release_nullable_utf(env, asr_path, c_asr);
    release_nullable_utf(env, vad_path, c_vad);
    return (jlong)(intptr_t)m;
}

JNIEXPORT jboolean JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSetParaFile(
    JNIEnv *env, jclass clazz, jlong models_ptr, jstring para_path, jobjectArray out_err
) {
    (void)clazz;
    tinyasr_models *m = (tinyasr_models *)(intptr_t)models_ptr;
    const char *c_para = get_nullable_utf(env, para_path);
    char err[512] = {0};

    int ok = tinyasr_set_para_file(m, c_para, err, sizeof(err));
    if (!ok) {
        set_out_string(env, out_err, err[0] ? err : "tinyasr_set_para_file failed");
    }

    release_nullable_utf(env, para_path, c_para);
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSetThreads(
    JNIEnv *env, jclass clazz, jlong models_ptr, jint threads
) {
    (void)env;
    (void)clazz;
    tinyasr_models *m = (tinyasr_models *)(intptr_t)models_ptr;
    if (m != NULL && threads >= 0) {
        tinyasr_set_threads(m, (uint32_t)threads);
    }
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFree(
    JNIEnv *env, jclass clazz, jlong models_ptr
) {
    (void)env;
    (void)clazz;
    tinyasr_free((tinyasr_models *)(intptr_t)models_ptr);
}

JNIEXPORT jint JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeChunkMs(
    JNIEnv *env, jclass clazz, jlong models_ptr
) {
    (void)env;
    (void)clazz;
    return (jint)tinyasr_chunk_ms((const tinyasr_models *)(intptr_t)models_ptr);
}

JNIEXPORT jint JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLangCount(
    JNIEnv *env, jclass clazz, jlong models_ptr
) {
    (void)env;
    (void)clazz;
    return (jint)tinyasr_lang_count((const tinyasr_models *)(intptr_t)models_ptr);
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLang(
    JNIEnv *env, jclass clazz, jlong models_ptr, jint index
) {
    (void)clazz;
    if (index < 0) return NULL;
    const char *s = tinyasr_lang((const tinyasr_models *)(intptr_t)models_ptr, (uint32_t)index);
    return new_nullable_utf(env, s);
}

/* ---- Live streaming session ---- */

JNIEXPORT jlong JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSessionNew(
    JNIEnv *env, jclass clazz, jlong models_ptr, jstring lang, jint beam, jboolean low_cpu, jobjectArray out_err
) {
    (void)clazz;
    const tinyasr_models *m = (const tinyasr_models *)(intptr_t)models_ptr;
    const char *c_lang = get_nullable_utf(env, lang);
    char err[512] = {0};

    tinyasr_session *s = tinyasr_session_new(
        m, c_lang, NULL, beam > 0 ? (uint32_t)beam : 0u, low_cpu ? 1 : 0, err, sizeof(err)
    );
    if (s == NULL) {
        set_out_string(env, out_err, err[0] ? err : "tinyasr_session_new failed");
    }

    release_nullable_utf(env, lang, c_lang);
    return (jlong)(intptr_t)s;
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSessionPush(
    JNIEnv *env, jclass clazz, jlong session_ptr, jfloatArray pcm
) {
    (void)clazz;
    tinyasr_session *s = (tinyasr_session *)(intptr_t)session_ptr;
    if (s == NULL || pcm == NULL) return NULL;

    jsize len = (*env)->GetArrayLength(env, pcm);
    if (len <= 0) return NULL;

    jfloat *samples = (*env)->GetFloatArrayElements(env, pcm, NULL);
    if (samples == NULL) return NULL;

    const char *json = tinyasr_session_push(s, samples, (size_t)len);
    (*env)->ReleaseFloatArrayElements(env, pcm, samples, JNI_ABORT);
    return new_nullable_utf(env, json);
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSessionFinish(
    JNIEnv *env, jclass clazz, jlong session_ptr
) {
    (void)clazz;
    tinyasr_session *s = (tinyasr_session *)(intptr_t)session_ptr;
    const char *json = tinyasr_session_finish(s);
    return new_nullable_utf(env, json);
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSessionLang(
    JNIEnv *env, jclass clazz, jlong session_ptr
) {
    (void)clazz;
    const char *s = tinyasr_session_lang((const tinyasr_session *)(intptr_t)session_ptr);
    return new_nullable_utf(env, s);
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSessionSetContext(
    JNIEnv *env, jclass clazz, jlong session_ptr,
    jstring title, jstring description, jstring caption, jfloat score
) {
    (void)clazz;
    tinyasr_session *s = (tinyasr_session *)(intptr_t)session_ptr;
    if (s == NULL) return;
    const char *c_title = get_nullable_utf(env, title);
    const char *c_desc = get_nullable_utf(env, description);
    const char *c_cap = get_nullable_utf(env, caption);

    tinyasr_session_set_context(s, c_title, c_desc, c_cap, score);

    release_nullable_utf(env, title, c_title);
    release_nullable_utf(env, description, c_desc);
    release_nullable_utf(env, caption, c_cap);
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeSessionFree(
    JNIEnv *env, jclass clazz, jlong session_ptr
) {
    (void)env;
    (void)clazz;
    tinyasr_session_free((tinyasr_session *)(intptr_t)session_ptr);
}

/* ---- Chunked file transcription ---- */

JNIEXPORT jlong JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileNew(
    JNIEnv *env, jclass clazz, jlong models_ptr, jstring lang, jint beam, jobjectArray out_err
) {
    (void)clazz;
    const tinyasr_models *m = (const tinyasr_models *)(intptr_t)models_ptr;
    const char *c_lang = get_nullable_utf(env, lang);
    char err[512] = {0};

    tinyasr_file *f = tinyasr_file_new(m, c_lang, beam > 0 ? (uint32_t)beam : 0u, err, sizeof(err));
    if (f == NULL) {
        set_out_string(env, out_err, err[0] ? err : "tinyasr_file_new failed");
    }

    release_nullable_utf(env, lang, c_lang);
    return (jlong)(intptr_t)f;
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileSetContext(
    JNIEnv *env, jclass clazz, jlong file_ptr,
    jstring title, jstring description, jstring caption, jfloat score
) {
    (void)clazz;
    tinyasr_file *f = (tinyasr_file *)(intptr_t)file_ptr;
    if (f == NULL) return;
    const char *c_title = get_nullable_utf(env, title);
    const char *c_desc = get_nullable_utf(env, description);
    const char *c_cap = get_nullable_utf(env, caption);

    tinyasr_file_set_context(f, c_title, c_desc, c_cap, score);

    release_nullable_utf(env, title, c_title);
    release_nullable_utf(env, description, c_desc);
    release_nullable_utf(env, caption, c_cap);
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFilePush(
    JNIEnv *env, jclass clazz, jlong file_ptr, jfloatArray pcm
) {
    (void)clazz;
    tinyasr_file *f = (tinyasr_file *)(intptr_t)file_ptr;
    if (f == NULL || pcm == NULL) return;

    jsize len = (*env)->GetArrayLength(env, pcm);
    if (len <= 0) return;

    jfloat *samples = (*env)->GetFloatArrayElements(env, pcm, NULL);
    if (samples == NULL) return;

    tinyasr_file_push(f, samples, (size_t)len);
    (*env)->ReleaseFloatArrayElements(env, pcm, samples, JNI_ABORT);
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileFinish(
    JNIEnv *env, jclass clazz, jlong file_ptr
) {
    (void)env;
    (void)clazz;
    tinyasr_file_finish((tinyasr_file *)(intptr_t)file_ptr);
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileLang(
    JNIEnv *env, jclass clazz, jlong file_ptr
) {
    (void)clazz;
    return new_nullable_utf(env, tinyasr_file_lang((const tinyasr_file *)(intptr_t)file_ptr));
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileNext(
    JNIEnv *env, jclass clazz, jlong file_ptr
) {
    (void)clazz;
    return new_nullable_utf(env, tinyasr_file_next((tinyasr_file *)(intptr_t)file_ptr));
}

JNIEXPORT jfloat JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileProgress(
    JNIEnv *env, jclass clazz, jlong file_ptr
) {
    (void)env;
    (void)clazz;
    return (jfloat)tinyasr_file_progress((const tinyasr_file *)(intptr_t)file_ptr);
}

JNIEXPORT jfloat JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFilePosition(
    JNIEnv *env, jclass clazz, jlong file_ptr
) {
    (void)env;
    (void)clazz;
    return (jfloat)tinyasr_file_position((const tinyasr_file *)(intptr_t)file_ptr);
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeFileFree(
    JNIEnv *env, jclass clazz, jlong file_ptr
) {
    (void)env;
    (void)clazz;
    tinyasr_file_free((tinyasr_file *)(intptr_t)file_ptr);
}

/* ---- Spoken language identification (tinylid) ---- */

JNIEXPORT jlong JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidLoad(
    JNIEnv *env, jclass clazz, jbyteArray model_bytes
) {
    (void)clazz;
    if (model_bytes == NULL) return 0;
    jsize len = (*env)->GetArrayLength(env, model_bytes);
    if (len <= 0) return 0;

    jbyte *bytes = (*env)->GetByteArrayElements(env, model_bytes, NULL);
    if (bytes == NULL) return 0;

    TinylidModel *m = tinylid_load((const uint8_t *)bytes, (size_t)len);
    (*env)->ReleaseByteArrayElements(env, model_bytes, bytes, JNI_ABORT);
    return (jlong)(intptr_t)m;
}

JNIEXPORT jint JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidSetVad(
    JNIEnv *env, jclass clazz, jlong lid_ptr, jbyteArray vad_bytes
) {
    (void)clazz;
    TinylidModel *m = (TinylidModel *)(intptr_t)lid_ptr;
    if (m == NULL || vad_bytes == NULL) return -1;

    jsize len = (*env)->GetArrayLength(env, vad_bytes);
    if (len <= 0) return -1;

    jbyte *bytes = (*env)->GetByteArrayElements(env, vad_bytes, NULL);
    if (bytes == NULL) return -1;

    int32_t rc = tinylid_set_vad(m, (const uint8_t *)bytes, (size_t)len);
    (*env)->ReleaseByteArrayElements(env, vad_bytes, bytes, JNI_ABORT);
    return (jint)rc;
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidSetThreads(
    JNIEnv *env, jclass clazz, jlong lid_ptr, jint threads
) {
    (void)env;
    (void)clazz;
    TinylidModel *m = (TinylidModel *)(intptr_t)lid_ptr;
    if (m != NULL && threads > 0) {
        tinylid_set_threads(m, (uint32_t)threads);
    }
}

JNIEXPORT jint JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidNumLanguages(
    JNIEnv *env, jclass clazz, jlong lid_ptr
) {
    (void)env;
    (void)clazz;
    TinylidModel *m = (TinylidModel *)(intptr_t)lid_ptr;
    return m != NULL ? (jint)tinylid_num_languages(m) : 0;
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidLanguage(
    JNIEnv *env, jclass clazz, jlong lid_ptr, jint index
) {
    (void)clazz;
    TinylidModel *m = (TinylidModel *)(intptr_t)lid_ptr;
    if (m == NULL || index < 0) return NULL;
    return new_nullable_utf(env, tinylid_language(m, (uint32_t)index));
}

JNIEXPORT jstring JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidDetect(
    JNIEnv *env, jclass clazz, jlong lid_ptr, jfloatArray pcm, jstring candidates, jfloatArray out_prob
) {
    (void)clazz;
    TinylidModel *m = (TinylidModel *)(intptr_t)lid_ptr;
    if (m == NULL || pcm == NULL) return NULL;

    jsize len = (*env)->GetArrayLength(env, pcm);
    if (len <= 0) return NULL;

    jfloat *samples = (*env)->GetFloatArrayElements(env, pcm, NULL);
    if (samples == NULL) return NULL;

    const char *c_candidates = get_nullable_utf(env, candidates);
    char lang_out[64] = {0};
    float prob = 0.0f;

    int32_t rc = tinylid_detect(m, samples, (size_t)len, c_candidates, lang_out, sizeof(lang_out), &prob);

    release_nullable_utf(env, candidates, c_candidates);
    (*env)->ReleaseFloatArrayElements(env, pcm, samples, JNI_ABORT);

    if (out_prob != NULL && (*env)->GetArrayLength(env, out_prob) >= 1) {
        (*env)->SetFloatArrayRegion(env, out_prob, 0, 1, &prob);
    }

    return (rc == 1 && lang_out[0] != '\0') ? (*env)->NewStringUTF(env, lang_out) : NULL;
}

JNIEXPORT void JNICALL
Java_com_imgndragon_tinyasr_TinyAsrNative_nativeLidFree(
    JNIEnv *env, jclass clazz, jlong lid_ptr
) {
    (void)env;
    (void)clazz;
    tinylid_free((TinylidModel *)(intptr_t)lid_ptr);
}
