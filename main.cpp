#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/power.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <vitaGL.h>
#include <kubridge.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <setjmp.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <poll.h>

extern "C" {
#include "so_util/so_util.h"
#include "FalsoJNI/FalsoJNI.h"
}

int _newlib_heap_size_user = 192 * 1024 * 1024;

#define DATA_PATH "ux0:data/annelids"
#define SO_PATH   DATA_PATH "/libannelids.so"

so_module annelids_mod;

// --- Android AAssetManager Emulation ---
typedef struct {
    void *buffer;
    size_t size;
} FakeAsset;

void *AAssetManager_fromJava(JNIEnv *env, jobject assetManager) {
    return (void *)0x1;
}

FakeAsset *AAssetManager_open(void *mgr, const char *filename, int mode) {
    char fullpath[512];
    snprintf(fullpath, sizeof(fullpath), "%s/assets/%s", DATA_PATH, filename);
    FILE *f = fopen(fullpath, "rb");
    if (!f) {
        sceClibPrintf("AAssetManager_open failed: %s\n", fullpath);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    size_t sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    FakeAsset *asset = (FakeAsset *)malloc(sizeof(FakeAsset));
    asset->size = sz;
    asset->buffer = malloc(sz);
    fread(asset->buffer, 1, sz, f);
    fclose(f);
    return asset;
}

off_t AAsset_getLength(FakeAsset *asset) {
    return asset ? (off_t)asset->size : 0;
}

const void *AAsset_getBuffer(FakeAsset *asset) {
    return asset ? asset->buffer : NULL;
}

void AAsset_close(FakeAsset *asset) {
    if (asset) {
        free(asset->buffer);
        free(asset);
    }
}

// --- Android NDK & Bionic Wrappers ---
int __android_log_write(int prio, const char *tag, const char *text) {
    sceClibPrintf("[%s] %s\n", tag ? tag : "Annelids", text ? text : "");
    return 0;
}

int __system_property_get(const char *name, char *value) {
    if (value) value[0] = '\0';
    return 0;
}

void *__memcpy_chk(void *dest, const void *src, size_t len, size_t dstlen) { return memcpy(dest, src, len); }
void *__memmove_chk(void *dest, const void *src, size_t len, size_t dstlen) { return memmove(dest, src, len); }
char *__strcpy_chk(char *dest, const char *src, size_t dstlen) { return strcpy(dest, src); }
char *__strncpy_chk(char *dest, const char *src, size_t len, size_t dstlen) { return strncpy(dest, src, len); }
char *__strncpy_chk2(char *dest, const char *src, size_t n, size_t s1, size_t s2) { return strncpy(dest, src, n); }
char *__strcat_chk(char *dest, const char *src, size_t dstlen) { return strcat(dest, src); }
char *__strchr_chk(const char *s, int c, size_t s_len) { return (char *)strchr(s, c); }
int __vsnprintf_chk(char *s, size_t maxlen, int flag, size_t slen, const char *format, va_list args) { return vsnprintf(s, maxlen, format, args); }
int __vsprintf_chk(char *s, int flag, size_t slen, const char *format, va_list args) { return vsprintf(s, format, args); }
ssize_t __read_chk(int fd, void *buf, size_t count, size_t buf_size) { return read(fd, buf, count); }
ssize_t __write_chk(int fd, const void *buf, size_t count, size_t buf_size) { return write(fd, buf, count); }
int __poll_chk(struct pollfd *fds, nfds_t nfds, int timeout, size_t fds_len) { return poll(fds, nfds, timeout); }
int __open_2(const char *pathname, int flags) { return open(pathname, flags); }
void __stack_chk_fail(void) { sceClibPrintf("STACK CHK FAIL!\n"); }
int __cxa_atexit(void (*func)(void *), void *arg, void *dso_handle) { return 0; }
void __cxa_finalize(void *dso_handle) {}
int __cxa_thread_atexit_impl(void (*func)(void *), void *obj, void *dso_symbol) { return 0; }
size_t __ctype_get_mb_cur_max(void) { return 1; }
uintptr_t dl_unwind_find_exidx(uintptr_t pc, int *pcount) { if (pcount) *pcount = 0; return 0; }
void ExecuteProgram(void) {}
void sincosf(float x, float *s, float *c) { *s = sinf(x); *c = cosf(x); }

static so_default_dynlib default_dynlib[] = {
    { "__cxa_finalize", (uintptr_t)&__cxa_finalize },
    { "__cxa_atexit", (uintptr_t)&__cxa_atexit },
    { "__cxa_thread_atexit_impl", (uintptr_t)&__cxa_thread_atexit_impl },
    { "__stack_chk_fail", (uintptr_t)&__stack_chk_fail },
    { "__ctype_get_mb_cur_max", (uintptr_t)&__ctype_get_mb_cur_max },
    { "__errno", (uintptr_t)&__errno },
    { "dl_unwind_find_exidx", (uintptr_t)&dl_unwind_find_exidx },
    { "ExecuteProgram", (uintptr_t)&ExecuteProgram },
    { "__android_log_write", (uintptr_t)&__android_log_write },
    { "__system_property_get", (uintptr_t)&__system_property_get },
    { "AAssetManager_fromJava", (uintptr_t)&AAssetManager_fromJava },
    { "AAssetManager_open", (uintptr_t)&AAssetManager_open },
    { "AAsset_getLength", (uintptr_t)&AAsset_getLength },
    { "AAsset_getBuffer", (uintptr_t)&AAsset_getBuffer },
    { "AAsset_close", (uintptr_t)&AAsset_close },
    { "__memcpy_chk", (uintptr_t)&__memcpy_chk },
    { "__memmove_chk", (uintptr_t)&__memmove_chk },
    { "__strcpy_chk", (uintptr_t)&__strcpy_chk },
    { "__strncpy_chk", (uintptr_t)&__strncpy_chk },
    { "__strncpy_chk2", (uintptr_t)&__strncpy_chk2 },
    { "__strcat_chk", (uintptr_t)&__strcat_chk },
    { "__strchr_chk", (uintptr_t)&__strchr_chk },
    { "__vsnprintf_chk", (uintptr_t)&__vsnprintf_chk },
    { "__vsprintf_chk", (uintptr_t)&__vsprintf_chk },
    { "__read_chk", (uintptr_t)&__read_chk },
    { "__write_chk", (uintptr_t)&__write_chk },
    { "__poll_chk", (uintptr_t)&__poll_chk },
    { "__open_2", (uintptr_t)&__open_2 },
    { "strcmp", (uintptr_t)&strcmp },
    { "strncmp", (uintptr_t)&strncmp },
    { "strlen", (uintptr_t)&strlen },
    { "strcpy", (uintptr_t)&strcpy },
    { "strchr", (uintptr_t)&strchr },
    { "strrchr", (uintptr_t)&strrchr },
    { "memchr", (uintptr_t)&memchr },
    { "free", (uintptr_t)&free },
    { "getenv", (uintptr_t)&getenv },
    { "setjmp", (uintptr_t)&setjmp },
    { "longjmp", (uintptr_t)&longjmp },
    { "close", (uintptr_t)&close },
    { "socket", (uintptr_t)&socket },
    { "connect", (uintptr_t)&connect },
    { "hypotf", (uintptr_t)&hypotf },
    { "fmaxf", (uintptr_t)&fmaxf },
    { "fminf", (uintptr_t)&fminf },
    { "floor", (uintptr_t)(double (*)(double))&floor },
    { "floorf", (uintptr_t)&floorf },
    { "ceilf", (uintptr_t)&ceilf },
    { "roundf", (uintptr_t)&roundf },
    { "lroundf", (uintptr_t)&lroundf },
    { "llround", (uintptr_t)(long long (*)(double))&llround },
    { "sincosf", (uintptr_t)&sincosf },
    { "cosf", (uintptr_t)&cosf },
    { "tanf", (uintptr_t)&tanf },
    { "atan2f", (uintptr_t)&atan2f },
};

int main(int argc, char *argv[]) {
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);

    vglInitExtended(0, 960, 544, 0x1800000, SCE_GXM_MULTISAMPLE_4X);

    sceIoMkdir(DATA_PATH, 0777);
    sceIoMkdir(DATA_PATH "/save", 0777);
    jni_init();

    if (so_file_load(&annelids_mod, SO_PATH, 0x98000000) < 0) {
        sceClibPrintf("Failed to load %s\n", SO_PATH);
        sceKernelExitProcess(0);
    }

    so_relocate(&annelids_mod);
    so_resolve(&annelids_mod, default_dynlib, sizeof(default_dynlib), 0);
    so_initialize(&annelids_mod);
    so_flush_caches(&annelids_mod);

    void (*nativeCreated)(JNIEnv *, jobject, jobject, jstring) =
        (void (*)(JNIEnv *, jobject, jobject, jstring))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeCreated");
    void (*nativeStart)(JNIEnv *, jobject) =
        (void (*)(JNIEnv *, jobject))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeStart");
    void (*nativeGLSurfaceCreated)(JNIEnv *, jobject) =
        (void (*)(JNIEnv *, jobject))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeGLSurfaceCreated");
    void (*nativeGLSurfaceChanged)(JNIEnv *, jobject, jint, jint) =
        (void (*)(JNIEnv *, jobject, jint, jint))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeGLSurfaceChanged");
    void (*nativeTick)(JNIEnv *, jobject) =
        (void (*)(JNIEnv *, jobject))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeTick");
    void (*nativeGLDrawFrame)(JNIEnv *, jobject) =
        (void (*)(JNIEnv *, jobject))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeGLDrawFrame");
    void (*nativeTouch)(JNIEnv *, jobject, jint, jint, jfloat, jfloat) =
        (void (*)(JNIEnv *, jobject, jint, jint, jfloat, jfloat))so_symbol(&annelids_mod, "Java_cz_gdmt_AnnelidsDemo_Annelids_nativeTouch");

    jstring savePath = jni.NewStringUTF(DATA_PATH "/save");
    if (nativeCreated) nativeCreated((&jni), NULL, NULL, savePath);
    if (nativeStart) nativeStart((&jni), NULL);
    if (nativeGLSurfaceCreated) nativeGLSurfaceCreated((&jni), NULL);
    if (nativeGLSurfaceChanged) nativeGLSurfaceChanged((&jni), NULL, 960, 544);

    SceTouchData touch;
    while (1) {
        sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
        if (nativeTouch && touch.reportNum > 0) {
            float x = (float)touch.report[0].x / 1920.0f * 960.0f;
            float y = (float)touch.report[0].y / 1088.0f * 544.0f;
            nativeTouch((&jni), NULL, 0, 0, x, y);
        }

        if (nativeTick) nativeTick((&jni), NULL);
        if (nativeGLDrawFrame) nativeGLDrawFrame((&jni), NULL);
        vglSwapBuffers(GL_FALSE);
    }

    return 0;
}
