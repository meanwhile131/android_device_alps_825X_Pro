/*
 * (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <dlfcn.h>
#include <pthread.h>
#include <setjmp.h>
#include <string.h>

typedef int (*LockFn)(pthread_mutex_t *);
typedef int (*UnlockFn)(pthread_mutex_t *);
typedef void (*FinishFn)(void);

/* EGL types/constants (avoid depending on EGL headers). */
typedef unsigned int EGLBoolean;
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef int EGLint;
typedef EGLBoolean (*ChooseConfigFn)(EGLDisplay, const EGLint *, EGLConfig *,
                                     EGLint, EGLint *);

#define EGL_FALSE 0
#define EGL_TRUE 1
#define EGL_NONE 0x3038
#define EGL_SURFACE_TYPE 0x3033
#define EGL_PBUFFER_BIT 0x0001
#define EGL_WINDOW_BIT 0x0004
#define EGL_PIXMAP_BIT 0x0002
#define EGL_SAMPLE_BUFFERS 0x3032
#define EGL_SAMPLES 0x3031

// Bionic marks a destroyed mutex by setting its first halfword to 0xffff.
#define MUTEX_DESTROYED 0xffff

static __thread jmp_buf glFinishJump;
static __thread int inGlFinish;

static int mutexDestroyed(void *mutex) {
    return mutex != 0 && *(volatile unsigned short *)mutex == MUTEX_DESTROYED;
}

static int lockHelper(pthread_mutex_t *mutex) {
    static LockFn realLock = NULL;

    if (realLock == 0) {
        realLock = (LockFn)dlsym(RTLD_NEXT, "pthread_mutex_lock");
    }
    if (realLock == 0) {
        return 0;
    }
    if (mutex != 0 && mutexDestroyed(mutex)) {
        // Locking a destroyed mutex makes bionic abort the process.
        // MediaTek GL code still touches such a mutex while flushing
        // render surfaces inside glFinish; unwind out of the nested
        // glFinish instead. Outside of glFinish, skip the invalid lock.
        if (inGlFinish) {
            longjmp(glFinishJump, 1);
        }
        return 0;
    }
    return realLock(mutex);
}

static int unlockHelper(pthread_mutex_t *mutex) {
    static UnlockFn realUnlock = NULL;

    if (realUnlock == 0) {
        realUnlock = (UnlockFn)dlsym(RTLD_NEXT, "pthread_mutex_unlock");
    }
    if (realUnlock == 0 || mutex == 0 || mutexDestroyed(mutex)) {
        return 0;
    }
    return realUnlock(mutex);
}

int pthread_mutex_lock(pthread_mutex_t *mutex) {
    return lockHelper(mutex);
}

int pthread_mutex_unlock(pthread_mutex_t *mutex) {
    return unlockHelper(mutex);
}

int PVRSRVLockMutex(void *mutex) {
    // PVRSRVLockMutex (libsrv_um.so) only tails into pthread_mutex_lock.
    return lockHelper((pthread_mutex_t *)mutex);
}

void glFinish(void) {
    static FinishFn realGlFinish = NULL;

    if (realGlFinish == 0) {
        realGlFinish = (FinishFn)dlsym(RTLD_NEXT, "glFinish");
    }
    if (realGlFinish == 0) {
        return;
    }
    if (setjmp(glFinishJump) == 0) {
        inGlFinish = 1;
        realGlFinish();
    }
    inGlFinish = 0;
}

static EGLint *findAttrib(EGLint *attribs, EGLint key) {
    for (EGLint *p = attribs; p && *p != EGL_NONE; p += 2) {
        if (*p == key) {
            return p + 1;
        }
    }
    return NULL;
}

static EGLBoolean tryChooseConfig(ChooseConfigFn real, EGLDisplay dpy,
                                  const EGLint *attrib_list, EGLConfig *configs,
                                  EGLint config_size, EGLint *num_config) {
    EGLBoolean ret = real(dpy, attrib_list, configs, config_size, num_config);
    return (ret == EGL_TRUE && num_config && *num_config > 0) ? EGL_TRUE : EGL_FALSE;
}

typedef EGLBoolean (*GetConfigsFn)(EGLDisplay, EGLConfig *, EGLint, EGLint *);
typedef EGLBoolean (*GetConfigAttribFn)(EGLDisplay, EGLConfig, EGLint, EGLint *);

static EGLBoolean choosePbufferConfigByScan(EGLDisplay dpy, EGLConfig *configs,
                                            EGLint config_size,
                                            EGLint *num_config) {
    static GetConfigsFn getConfigs = NULL;
    static GetConfigAttribFn getConfigAttrib = NULL;
    EGLConfig all[256];
    EGLint total = 0;
    EGLint i;

    if (!configs || config_size < 1 || !num_config) {
        return EGL_FALSE;
    }
    if (!getConfigs) {
        getConfigs = (GetConfigsFn)dlsym(RTLD_NEXT, "eglGetConfigs");
    }
    if (!getConfigAttrib) {
        getConfigAttrib = (GetConfigAttribFn)dlsym(RTLD_NEXT, "eglGetConfigAttrib");
    }
    if (!getConfigs || !getConfigAttrib) {
        return EGL_FALSE;
    }
    if (getConfigs(dpy, NULL, 0, &total) != EGL_TRUE || total <= 0) {
        return EGL_FALSE;
    }
    if (total > (EGLint)(sizeof(all) / sizeof(all[0]))) {
        total = (EGLint)(sizeof(all) / sizeof(all[0]));
    }
    if (getConfigs(dpy, all, total, &total) != EGL_TRUE || total <= 0) {
        return EGL_FALSE;
    }
    for (i = 0; i < total; i++) {
        EGLint surfaceType = 0;
        EGLint r = 0, g = 0, b = 0, a = 0;
        if (getConfigAttrib(dpy, all[i], EGL_SURFACE_TYPE, &surfaceType) != EGL_TRUE) {
            continue;
        }
        if ((surfaceType & EGL_PBUFFER_BIT) == 0) {
            continue;
        }
        /* Prefer an RGBA8888 config for Flutter/Impeller. */
        (void)getConfigAttrib(dpy, all[i], 0x3024 /*EGL_RED_SIZE*/, &r);
        (void)getConfigAttrib(dpy, all[i], 0x3023 /*EGL_GREEN_SIZE*/, &g);
        (void)getConfigAttrib(dpy, all[i], 0x3022 /*EGL_BLUE_SIZE*/, &b);
        (void)getConfigAttrib(dpy, all[i], 0x3021 /*EGL_ALPHA_SIZE*/, &a);
        if (r == 8 && g == 8 && b == 8 && a == 8) {
            configs[0] = all[i];
            *num_config = 1;
            return EGL_TRUE;
        }
    }
    /* Any pbuffer-capable config is better than crashing. */
    for (i = 0; i < total; i++) {
        EGLint surfaceType = 0;
        if (getConfigAttrib(dpy, all[i], EGL_SURFACE_TYPE, &surfaceType) != EGL_TRUE) {
            continue;
        }
        if (surfaceType & EGL_PBUFFER_BIT) {
            configs[0] = all[i];
            *num_config = 1;
            return EGL_TRUE;
        }
    }
    return EGL_FALSE;
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attrib_list,
                           EGLConfig *configs, EGLint config_size,
                           EGLint *num_config) {
    static ChooseConfigFn real = NULL;
    EGLint copied[64];
    size_t count = 0;
    EGLint *surfaceType;
    EGLint *sampleBuffers;
    EGLint *samples;
    EGLint *stencil;
    EGLint *depth;
    EGLint savedSurfaceType = 0;
    EGLint savedSampleBuffers = 0;
    EGLint savedSamples = 0;
    EGLint savedStencil = 0;
    EGLint savedDepth = 0;
    int hasSampleBuffers = 0;
    int hasSamples = 0;
    int hasStencil = 0;
    int hasDepth = 0;
    int pbufferOnly = 0;

    if (!real) {
        real = (ChooseConfigFn)dlsym(RTLD_NEXT, "eglChooseConfig");
    }
    if (!real) {
        return EGL_FALSE;
    }

    if (tryChooseConfig(real, dpy, attrib_list, configs, config_size, num_config)) {
        return EGL_TRUE;
    }

    /* Copy attrib list so we can relax it for PowerVR/MTK quirks. */
    if (!attrib_list) {
        return EGL_FALSE;
    }
    while (attrib_list[count] != EGL_NONE) {
        if (count + 3 >= (sizeof(copied) / sizeof(copied[0]))) {
            return EGL_FALSE;
        }
        copied[count] = attrib_list[count];
        count++;
        copied[count] = attrib_list[count];
        count++;
    }
    copied[count] = EGL_NONE;

    surfaceType = findAttrib(copied, EGL_SURFACE_TYPE);
    sampleBuffers = findAttrib(copied, EGL_SAMPLE_BUFFERS);
    samples = findAttrib(copied, EGL_SAMPLES);
    stencil = findAttrib(copied, 0x3026 /*EGL_STENCIL_SIZE*/);
    depth = findAttrib(copied, 0x3025 /*EGL_DEPTH_SIZE*/);
    if (sampleBuffers) { hasSampleBuffers = 1; savedSampleBuffers = *sampleBuffers; }
    if (samples) { hasSamples = 1; savedSamples = *samples; }
    if (stencil) { hasStencil = 1; savedStencil = *stencil; }
    if (depth) { hasDepth = 1; savedDepth = *depth; }
    if (surfaceType && *surfaceType == EGL_PBUFFER_BIT) {
        pbufferOnly = 1;
        savedSurfaceType = *surfaceType;
    }

    /*
     * Flutter Impeller requests an offscreen config with PBUFFER_BIT only.
     * PowerVR on AC8257 may not expose that exact config. Keep PBUFFER_BIT so
     * the returned config can actually create a pbuffer surface.
     */
    if (pbufferOnly) {
        *surfaceType = EGL_PBUFFER_BIT | EGL_WINDOW_BIT;
        if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
            return EGL_TRUE;
        }
        *surfaceType = savedSurfaceType;

        /* Drop MSAA but keep pbuffer requirement. */
        if ((hasSampleBuffers && savedSampleBuffers > 0) || (hasSamples && savedSamples > 1)) {
            if (hasSampleBuffers) *sampleBuffers = 0;
            if (hasSamples) *samples = 0;
            if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
                return EGL_TRUE;
            }
            *surfaceType = EGL_PBUFFER_BIT | EGL_WINDOW_BIT;
            if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
                return EGL_TRUE;
            }
            *surfaceType = savedSurfaceType;
        }

        /* Relax stencil/depth while keeping pbuffer. */
        if (hasStencil) *stencil = 0;
        if (hasDepth) *depth = 0;
        if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
            return EGL_TRUE;
        }
        *surfaceType = EGL_PBUFFER_BIT | EGL_WINDOW_BIT;
        if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
            return EGL_TRUE;
        }
        *surfaceType = savedSurfaceType;

        /* Restore relaxed values except keep MSAA off; try with original stencil/depth. */
        if (hasStencil) *stencil = savedStencil;
        if (hasDepth) *depth = savedDepth;
        if (hasSampleBuffers) *sampleBuffers = 0;
        if (hasSamples) *samples = 0;
        if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
            return EGL_TRUE;
        }

        /* Last resort: pick any real PBUFFER-capable config from the driver. */
        if (choosePbufferConfigByScan(dpy, configs, config_size, num_config)) {
            return EGL_TRUE;
        }
        return EGL_FALSE;
    }

    /*
     * Non-pbuffer case: MSAA configs may be unavailable on PowerVR.
     * Drop MSAA and retry.
     */
    if ((hasSampleBuffers && savedSampleBuffers > 0) || (hasSamples && savedSamples > 1)) {
        if (hasSampleBuffers) *sampleBuffers = 0;
        if (hasSamples) *samples = 0;
        if (tryChooseConfig(real, dpy, copied, configs, config_size, num_config)) {
            return EGL_TRUE;
        }
    }

    return EGL_FALSE;
}
