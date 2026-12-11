/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * 825X_Pro: front-panel hardware buttons.
 *
 * The buttons on this head unit are not wired to the MTK keypad matrix.
 * They are read by the external MCU on UART4 (/dev/ttyS3) and reported to
 * Android by the vendor library libts59xhw.so (the same library the stock
 * MainUI uses through com.yyw.ts70xhw.Mcu).
 *
 * Stock MainUI polls Mcu.mcutask() and Mcu.GetPkey()/GetRkey()/GetEkey()/
 * GetSkey() and turns those vendor key codes into in-app actions.  It is not
 * installed on LineageOS, so nothing ever drains the MCU key queue and the
 * buttons appear dead even though the MCU is receiving them.  Like stock,
 * the library and this helper live on /system so vendor.img can stay stock.
 *
 * This daemon does the polling and re-publishes each key as a standard Linux
 * input event through uinput, so Android's normal key handling applies
 * (Generic.kl maps them to Android keycodes).  The mapping can be changed at
 * runtime with persist.mcu_keys.<name> properties (decimal Linux keycode,
 * 0 disables the key).
 *
 * One bit of stock MainUI behaviour is reproduced here as well: the backlight
 * is driven by the MCU, not by Android's light HAL. Stock calls BklTurn()
 * whenever a key arrives while BklisOn() says the panel is dark. Without that
 * the LCD stays off after Android blanks it on sleep.
 */

#define LOG_TAG "mcu_keys"

#include <cutils/android_reboot.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <log/log.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

extern int __system_property_get(const char *name, char *value);

/* From libts59xhw.so (32-bit).  These are plain C ABI functions; the stock
 * JNI wrapper just forwards to them.  Loaded at runtime so the daemon can be
 * built independently of the proprietary blob. */
typedef int (*mcu_fn)(void);
static mcu_fn mcu_init;
static mcu_fn mcu_next;
static mcu_fn mcu_task;
static mcu_fn mcu_get_pkey;
static mcu_fn mcu_get_rkey;
static mcu_fn mcu_get_ekey;
static mcu_fn mcu_get_skey;
/* Used to restore the stock MCU backlight state (see above). */
static mcu_fn mcu_bkl_is_on;
static mcu_fn mcu_bkl_turn;
/* Stock MainUI power-state handshake (see DealTask()/CheckPoweroffState()). */
static mcu_fn mcu_get_pow_state;
static mcu_fn mcu_send_bye_bye;
/* Optional MCU power settings, logged to understand the standby timing. */
static mcu_fn mcu_get_standby_time;
static mcu_fn mcu_get_accoff_filter;

/* Vendor key codes from KeyDef.java in the stock MainUI. */
struct key_map {
    const char *name;
    int mcu_code;
    int keycode;
};

static struct key_map key_map[] = {
    /* front panel, panel-key codes */
    /* NOTE: Android Generic.kl maps Linux 102 (KEY_HOME) to MOVE_HOME, but
     * Linux 172 (KEY_HOMEPAGE) to Android HOME. Use 172 for "go home screen". */
    { "menu",   0x008, KEY_HOMEPAGE },    /* PKEY_MENU / MENU -> home screen */
    { "phone",  0x017, KEY_PHONE },        /* PKEY_BT / PHONE */
    { "phone",  0x01d, KEY_PHONE },        /* PKEY_TELCALLON */
    { "phone",  0x01e, KEY_PHONE },        /* PKEY_TELCALLOF */
    { "back",   0x016, KEY_BACK },        /* PKEY_RETURN / BACK */
    { "navi",   0x00b, KEY_WWW },         /* PKEY_NAVI -> navigator app (configurable via navi_app prop) */
    { "music",  0x01c, KEY_MEDIA },       /* PKEY_MEDIA / MUSIC */
    { "mode",   0x00a, KEY_CONFIG },      /* PKEY_MODE */
    { "music",   0x00f, KEY_CONFIG },      /* PKEY_MODE */
    { "band",   0x02b, KEY_NEXTSONG },    /* PKEY_RADIO_BAND */
    { "sel",    0x007, KEY_ENTER },       /* PKEY_SET / SEL */
    { "volup",  0x013, KEY_VOLUMEUP },    /* PKEY_VOLUP */
    { "voldn",  0x014, KEY_VOLUMEDOWN },  /* PKEY_VOLDN */

    /* Stock MainUI treats the VOL knob press as PKEY_MUTE, not power. */
    { "mute",   0x010, KEY_MUTE },        /* PKEY_MUTE / VOL knob press */

    /* Power keys from the stock key definitions (other hardware/remote). */
    { "power",  0x046, KEY_POWER },       /* PKEY_POWER */
    { "power",  0x13a, KEY_POWER },       /* RKEY_POWER */
    { "power",  0x301, KEY_POWER },       /* SKEY_POWEWR_1 */

    /* remote/rotary-key codes used by the same panel */
    { "menu",   0x103, KEY_HOMEPAGE },    /* RKEY_MENU -> home screen */
    { "phone",  0x151, KEY_PHONE },        /* RKEY_BT */
    { "phone",  0x111, KEY_PHONE },        /* RKEY_TELCALLON */
    { "phone",  0x112, KEY_PHONE },        /* RKEY_TELCALLOF */
    { "back",   0x110, KEY_BACK },        /* RKEY_RETURN */
    { "navi",   0x106, KEY_WWW },         /* RKEY_NAVI -> navigator app (configurable via navi_app prop) */
    { "mode",   0x105, KEY_CONFIG },      /* RKEY_MODE */
    { "band",   0x107, KEY_NEXTSONG },    /* RKEY_BAND */
    { "sel",    0x137, KEY_ENTER },       /* RKEY_MEDIA_SEL */
    { "volup",  0x10e, KEY_VOLUMEUP },    /* RKEY_VOLINC */
    { "voldn",  0x10f, KEY_VOLUMEDOWN },  /* RKEY_VOLDEC */

    /* encoder keys from the two rotary knobs */
    { "voldn",  0x201, KEY_VOLUMEDOWN },  /* EKEY_VOLDN */
    { "volup",  0x202, KEY_VOLUMEUP },    /* EKEY_VOLUP */
    { "tundn",  0x203, KEY_PREVIOUSSONG },/* EKEY_TUNDEC */
    { "tunup",  0x204, KEY_NEXTSONG },    /* EKEY_TUNINC */
};

#define BITS_PER_LONG (sizeof(unsigned long) * 8)
#define NBITS(x) (((x) + BITS_PER_LONG - 1) / BITS_PER_LONG)
#define KEY_BITS NBITS(KEY_MAX)
/* 10 * 50 ms: long enough to reject ignition glitches. */
#define ACC_OFF_TICKS 10
/* The main loop runs at 50 ms per tick. */
#define TICKS_PER_SECOND 20
/* Default grace period before powering off after ignition-off. Keep it short:
 * the MCU cuts power on its own after a few seconds, and a longer wait races
 * that cut and loses the clean shutdown. It still covers brief ignition
 * blips; the value can be raised with
 * persist.mcu_keys.acc_off_shutdown_delay. */
#define ACC_OFF_SHUTDOWN_DELAY 3
/* Power events are mirrored here with fsync so they survive the abrupt MCU
 * power cut, unlike logcat/dmesg which live in RAM. Only a few lines are
 * written per ignition cycle; the file is capped so it cannot grow forever. */
#define POWER_LOG_PATH "/data/misc/mcu_keys_power.log"
#define POWER_LOG_MAX_BYTES (64 * 1024)
/* KEY_WAKEUP is idempotent, so retry it twice while the ignition is on: a
 * spurious power key can blank the panel again right after it came back. */
#define WAKE_RETRY_TICKS 40
#define WAKE_RETRIES 2

static volatile sig_atomic_t running = 1;

static void on_signal(int sig) {
    (void)sig;
    running = 0;
}

/* Suspend problems on this unit are reported from dmesg, which logcat never
 * reaches, so mirror the power decisions there as well. */
static int kmsg_fd = -1;

static void kmsg(const char *fmt, ...) {
    char buf[160];
    va_list ap;
    int n;

    if (kmsg_fd < 0) return;
    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n > (int)sizeof(buf) - 1) n = (int)sizeof(buf) - 1;
    ssize_t w = write(kmsg_fd, buf, (size_t)n);
    (void)w;
}

/* Append a timestamped power event to /data and fsync it, so it survives the
 * MCU cutting power; logcat and dmesg are RAM only. Also mirror to dmesg. */
static void power_log(const char *fmt, ...) {
    char msg[160];
    char line[224];
    va_list ap;
    struct timespec ts;
    int n, len, fd;
    ssize_t w;

    va_start(ap, fmt);
    n = vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    kmsg("mcu_keys: %s", msg);

    clock_gettime(CLOCK_REALTIME, &ts);
    len = snprintf(line, sizeof(line), "%ld.%03ld %s", (long)ts.tv_sec,
                   ts.tv_nsec / 1000000, msg);
    if (len <= 0) return;
    if (len > (int)sizeof(line) - 1) len = (int)sizeof(line) - 1;
    if (line[len - 1] != '\n' && len < (int)sizeof(line) - 1) line[len++] = '\n';

    fd = open(POWER_LOG_PATH, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd < 0) return;
    w = write(fd, line, len);
    if (w == len) fsync(fd);
    close(fd);
}

/* Keep the persistent log bounded; only the recent ignition cycles matter. */
static void power_log_trim(void) {
    struct stat st;
    if (stat(POWER_LOG_PATH, &st) != 0 || st.st_size <= POWER_LOG_MAX_BYTES) return;
    int fd = open(POWER_LOG_PATH, O_WRONLY | O_TRUNC | O_CLOEXEC);
    if (fd >= 0) close(fd);
}

static int prop_int(const char *name, int def) {
    char value[92];
    int n = __system_property_get(name, value);
    if (n <= 0) return def;
    value[n] = '\0';
    int v = atoi(value);
    return v; /* 0 disables the key */
}

static void apply_properties(void) {
    for (size_t i = 0; i < sizeof(key_map) / sizeof(key_map[0]); i++) {
        char name[96];
        snprintf(name, sizeof(name), "persist.mcu_keys.%s", key_map[i].name);
        int value = prop_int(name, -1);
        if (value != -1 && value != key_map[i].keycode) {
            key_map[i].keycode = value;
            ALOGI("key 0x%03x (%s) -> %d (property)", key_map[i].mcu_code,
                  key_map[i].name, value);
        }
    }
}

static int create_uinput(void) {
    int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd < 0) {
        ALOGE("cannot open /dev/uinput: %s", strerror(errno));
        return -1;
    }
    if (ioctl(fd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(fd, UI_SET_EVBIT, EV_SYN) < 0) {
        ALOGE("UI_SET_EVBIT failed: %s", strerror(errno));
        close(fd);
        return -1;
    }

    unsigned long bits[KEY_BITS] = {0};
    for (size_t i = 0; i < sizeof(key_map) / sizeof(key_map[0]); i++) {
        int code = key_map[i].keycode;
        if (code <= 0 || code >= KEY_MAX) continue;
        if (bits[code / BITS_PER_LONG] & (1UL << (code % BITS_PER_LONG))) continue;
        bits[code / BITS_PER_LONG] |= 1UL << (code % BITS_PER_LONG);
        if (ioctl(fd, UI_SET_KEYBIT, code) < 0) {
            ALOGE("UI_SET_KEYBIT(%d) failed: %s", code, strerror(errno));
        }
    }
    /* KEY_WAKEUP/KEY_SLEEP are not MCU keys; they drive the screen at ACC-on
     * and ACC-off. */
    if (ioctl(fd, UI_SET_KEYBIT, KEY_WAKEUP) < 0) {
        ALOGE("UI_SET_KEYBIT(KEY_WAKEUP) failed: %s", strerror(errno));
    }
    if (ioctl(fd, UI_SET_KEYBIT, KEY_SLEEP) < 0) {
        ALOGE("UI_SET_KEYBIT(KEY_SLEEP) failed: %s", strerror(errno));
    }

    struct uinput_setup setup;
    memset(&setup, 0, sizeof(setup));
    snprintf(setup.name, UINPUT_MAX_NAME_SIZE, "825X_Pro MCU Keys");
    setup.id.bustype = BUS_HOST;
    setup.id.vendor = 0x8257;
    setup.id.product = 0x8257;
    setup.id.version = 1;
    if (ioctl(fd, UI_DEV_SETUP, &setup) < 0) {
        ALOGE("UI_DEV_SETUP failed: %s", strerror(errno));
        close(fd);
        return -1;
    }
    if (ioctl(fd, UI_DEV_CREATE) < 0) {
        ALOGE("UI_DEV_CREATE failed: %s", strerror(errno));
        close(fd);
        return -1;
    }
    return fd;
}

static void send_key(int fd, int code, int value) {
    struct input_event ev;
    memset(&ev, 0, sizeof(ev));
    gettimeofday(&ev.time, NULL);
    ev.type = EV_KEY;
    ev.code = code;
    ev.value = value;
    if (write(fd, &ev, sizeof(ev)) != (ssize_t)sizeof(ev)) {
        ALOGE("write EV_KEY failed: %s", strerror(errno));
    }
    memset(&ev, 0, sizeof(ev));
    gettimeofday(&ev.time, NULL);
    ev.type = EV_SYN;
    ev.code = SYN_REPORT;
    ev.value = 0;
    if (write(fd, &ev, sizeof(ev)) != (ssize_t)sizeof(ev)) {
        ALOGE("write EV_SYN failed: %s", strerror(errno));
    }
}

/* The panel backlight is switched by the MCU over UART, not by Android's
 * light HAL. Stock MainUI calls BklTurn() when BklisOn() says the panel is
 * dark. BklTurn() cycles a 3-state value and BklisOn() reports "on" for two
 * of them, so keep toggling until the panel is reported on again. */
static void wake_backlight(void) {
    for (int tries = 0; tries < 3; tries++) {
        if (mcu_bkl_is_on() != 0) return;
        ALOGI("backlight off -> BklTurn() (%d)", tries);
        mcu_bkl_turn();
    }
    ALOGW("could not restore MCU backlight");
}

/* Stock Notifier.setSuspendState() uses this to mark quickboot transitions
 * for the bootloader. The node records the last state; it does not suspend. */
static void write_boot_state(const char *state) {
    int fd = open("/sys/boot/state", O_WRONLY);
    if (fd < 0) {
        ALOGE("open /sys/boot/state: %s", strerror(errno));
        return;
    }
    size_t len = strlen(state);
    if (write(fd, state, len) != (ssize_t)len)
        ALOGE("write /sys/boot/state: %s", strerror(errno));
    close(fd);
}

/* The vendor kernel stubs /sys/class/graphics/fb0/blank's show_blank() to
 * return 0, so the display state cannot be read from there. KEY_WAKEUP and
 * KEY_SLEEP are the safe substitutes: PhoneWindowManager treats them as a
 * wake key and a sleep key respectively, and unlike KEY_POWER neither toggles.
 * A KEY_POWER injected on ACC-off used to wake a screen that was already off. */
static void wake_screen(int fd) {
    send_key(fd, KEY_WAKEUP, 1);
    usleep(60000);
    send_key(fd, KEY_WAKEUP, 0);
}

static void sleep_screen(int fd) {
    send_key(fd, KEY_SLEEP, 1);
    usleep(60000);
    send_key(fd, KEY_SLEEP, 0);
}

/* Clean Android power-off. init performs the shutdown from sys.powerctl, so
 * filesystems are synced and services are stopped in the normal order. */
static int request_shutdown(void) {
    power_log("requesting Android shutdown");
    int rc = android_reboot(ANDROID_RB_POWEROFF, 0, NULL);
    if (rc != 0) ALOGE("android_reboot(poweroff) failed: %d", rc);
    power_log("android_reboot(shutdown) = %d", rc);
    return rc;
}

/* Keep the system from suspending while the shutdown timer runs. Without
 * this the kernel freezes userspace after KEY_SLEEP and the timer would never
 * fire if the MCU did not cut power by itself. */
#define ACC_OFF_WAKE_LOCK "mcu_keys_acc_off"

static void set_acc_off_wake_lock(int lock) {
    const char *path = lock ? "/sys/power/wake_lock" : "/sys/power/wake_unlock";
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        ALOGW("open %s: %s", path, strerror(errno));
        return;
    }
    ssize_t n = write(fd, ACC_OFF_WAKE_LOCK, strlen(ACC_OFF_WAKE_LOCK));
    if (n != (ssize_t)strlen(ACC_OFF_WAKE_LOCK)) {
        ALOGW("write %s: %s", path, strerror(errno));
        power_log("wake lock %s failed", lock ? "acquire" : "release");
    } else {
        power_log("wake lock %s", lock ? "acquired" : "released");
    }
    close(fd);
}

/* Ignition-on has to bring the panel back itself: nothing else tells Android
 * to leave sleep, and the MCU keeps its backlight switch off until BklTurn(). */
static void resume_panel(int fd) {
    ALOGI("ACC on -> wake screen");
    power_log("ACC on, waking screen");
    wake_screen(fd);
    wake_backlight();
}

static void launch_app(const char *spec) {
    char cmd[256];
    /* spec can be "pkg/activity" (component) or "pkg" (launcher intent). */
    if (strchr(spec, '/')) {
        snprintf(cmd, sizeof(cmd),
                 "/system/bin/am start --user 0 -n %s >/dev/null 2>&1 &", spec);
    } else {
        snprintf(cmd, sizeof(cmd),
                 "/system/bin/monkey --pct-syskeys 0 -p %s -c android.intent.category.LAUNCHER 1 >/dev/null 2>&1 &",
                 spec);
    }
    ALOGI("launch app: %s", cmd);
    int rc = system(cmd);
    if (rc != 0) ALOGE("launch app failed rc=%d", rc);
}

static void handle_key(int fd, int mcu_code, const char *kind) {
    if (mcu_code == 0 || mcu_code == 0x51) return; /* 0x51 = held/repeat sentinel */
    for (size_t i = 0; i < sizeof(key_map) / sizeof(key_map[0]); i++) {
        if (key_map[i].mcu_code != mcu_code) continue;

        /* Per-key app override: persist.mcu_keys.<name>_app=<pkg[/activity]> */
        char app_prop[96];
        char app[128];
        snprintf(app_prop, sizeof(app_prop), "persist.mcu_keys.%s_app", key_map[i].name);
        int n = __system_property_get(app_prop, app);
        if (n > 0) {
            app[n] = '\0';
            ALOGI("%s key 0x%03x (%s) -> app %s", kind, mcu_code,
                  key_map[i].name, app);
            wake_backlight();
            launch_app(app);
            return;
        }

        int code = key_map[i].keycode;
        if (code <= 0 || code >= KEY_MAX) return;
        ALOGI("%s key 0x%03x -> Linux key %d (%s)", kind, mcu_code, code,
              key_map[i].name);
        wake_backlight();
        send_key(fd, code, 1);
        usleep(60000);
        send_key(fd, code, 0);
        return;
    }
    ALOGW("unmapped %s key 0x%03x", kind, mcu_code);
}

static int load_mcu_library(void) {
    char path[192];
    int n = __system_property_get("persist.mcu_keys.library", path);
    if (n <= 0) {
        strlcpy(path, "/system/lib/libts59xhw.so", sizeof(path));
    } else {
        path[n] = '\0';
    }
    void *handle = dlopen(path, RTLD_NOW);
    if (!handle) {
        ALOGE("dlopen %s failed: %s", path, dlerror());
        return -1;
    }
    ALOGI("loaded %s", path);
    mcu_init = (mcu_fn)dlsym(handle, "Init");
    mcu_next = (mcu_fn)dlsym(handle, "mcunext");
    mcu_task = (mcu_fn)dlsym(handle, "mcutask");
    mcu_get_pkey = (mcu_fn)dlsym(handle, "GetPkey");
    mcu_get_rkey = (mcu_fn)dlsym(handle, "GetRkey");
    mcu_get_ekey = (mcu_fn)dlsym(handle, "GetEkey");
    mcu_get_skey = (mcu_fn)dlsym(handle, "GetSkey");
    mcu_bkl_is_on = (mcu_fn)dlsym(handle, "BklisOn");
    mcu_bkl_turn = (mcu_fn)dlsym(handle, "BklTurn");
    mcu_get_pow_state = (mcu_fn)dlsym(handle, "GetPowState");
    mcu_send_bye_bye = (mcu_fn)dlsym(handle, "SendByeBye");
    mcu_get_standby_time = (mcu_fn)dlsym(handle, "GetStandByTime");
    mcu_get_accoff_filter = (mcu_fn)dlsym(handle, "GetAccoffFilter");
    if (!mcu_init || !mcu_next || !mcu_task || !mcu_get_pkey || !mcu_get_rkey ||
        !mcu_get_ekey || !mcu_get_skey || !mcu_bkl_is_on || !mcu_bkl_turn ||
        !mcu_get_pow_state || !mcu_send_bye_bye) {
        ALOGE("dlsym failed: %s", dlerror());
        return -1;
    }
    return 0;
}

int main(void) {
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);

    power_log_trim();
    apply_properties();

    if (load_mcu_library() < 0) return 1;

    int rc = mcu_init();
    ALOGI("Init() = %d", rc);

    int fd = create_uinput();
    if (fd < 0) return 1;

    /* Optional self-test: set persist.mcu_keys.test to a vendor key code
     * (decimal, e.g. 8 for MENU) to inject one synthetic press at startup. */
    int test_code = prop_int("debug.mcu_keys.test", 0);
    if (test_code) {
        /* Give InputReader time to open the uinput node before injecting. */
        usleep(500000);
        handle_key(fd, test_code, "test");
    }

    int acc_handshake = prop_int("persist.mcu_keys.acc_handshake", 1);
    /* Default to stock behaviour: sleep/suspend and let the MCU cut power
     * (0.00 A standby). A clean Android shutdown can leave the SoC rail in a
     * low-power state that still draws ~0.12 A on this unit, so it is opt-in. */
    int acc_shutdown = prop_int("persist.mcu_keys.acc_off_shutdown", 0);
    /* Debug hook: pretend the ignition is off to exercise the power path
     * without pulling the wire. */
    int force_acc_off = prop_int("debug.mcu_keys.force_acc_off", 0);
    int shutdown_delay = prop_int("persist.mcu_keys.acc_off_shutdown_delay",
                                  ACC_OFF_SHUTDOWN_DELAY);
    if (shutdown_delay < 0) shutdown_delay = 0;
    unsigned int shutdown_ticks = (unsigned int)shutdown_delay * TICKS_PER_SECOND;
    if (shutdown_ticks < ACC_OFF_TICKS) shutdown_ticks = ACC_OFF_TICKS;

    ALOGI("825X_Pro MCU key daemon running");
    ALOGI("ACC off policy: handshake=%d shutdown=%d delay=%ds", acc_handshake,
          acc_shutdown, shutdown_delay);
    int standby = mcu_get_standby_time ? mcu_get_standby_time() : -1;
    int accoff_filter = mcu_get_accoff_filter ? mcu_get_accoff_filter() : -1;
    ALOGI("MCU standby=%d accoff_filter=%d", standby, accoff_filter);
    power_log("start: handshake=%d shutdown=%d delay=%ds standby=%d accoff_filter=%d",
              acc_handshake, acc_shutdown, shutdown_delay, standby, accoff_filter);
    unsigned int ticks = 0;
    unsigned int acc_off_ticks = 0;
    int acc_off = -1;
    int acc_was_off = 0;
    int bye_sent = 0;
    int shutdown_started = 0;
    int acc_off_wake_lock = 0;
    int wake_retries = WAKE_RETRIES;
    unsigned int wake_retry_ticks = 0;

    kmsg_fd = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);
    if (kmsg_fd < 0) ALOGW("no /dev/kmsg: %s", strerror(errno));

    while (running) {
        int task_rc = mcu_task();
        ticks++;
        /* MainUI calls mcunext() only after mcutask() has brought the MCU
         * link up (it opens UART4 in the first few passes). Calling it too
         * early makes c_Uart4Read() dereference a null context. */
        if (ticks == 20) ALOGI("mcunext() = %d", mcu_next());
        if (ticks % 100 == 0) ALOGI("mcutask() = %d", task_rc);

        /* Stock MainUI.GetMcuState(): state 3 is ACC off, 0/2 are ACC on. */
        int pow = mcu_get_pow_state();
        int off = force_acc_off || !((pow & 0x2) || (pow & 0x8));
        if (off != acc_off) {
            ALOGI("ACC %s (pow=0x%02x)", off ? "off" : "on", pow);
            power_log("ACC %s (pow=0x%02x)", off ? "off" : "on", pow);
            if (!off) {
                write_boot_state("resume_end");
                /* Only a real ignition cycle needs the panel woken up; at
                 * boot the screen is already being brought up by Android. */
                if (acc_was_off) {
                    resume_panel(fd);
                    wake_retry_ticks = 0;
                    wake_retries = 0;
                }
            }
            if (off && acc_shutdown && !acc_off_wake_lock) {
                set_acc_off_wake_lock(1);
                acc_off_wake_lock = 1;
            } else if (!off && acc_off_wake_lock) {
                set_acc_off_wake_lock(0);
                acc_off_wake_lock = 0;
            }
            acc_off = off;
            acc_off_ticks = 0;
            bye_sent = 0;
            shutdown_started = 0;
        }
        if (off) {
            acc_was_off = 1;
            acc_off_ticks++;
        }
        if (off && acc_handshake && !bye_sent && acc_off_ticks >= ACC_OFF_TICKS) {
            write_boot_state("suspend_start");
            int bye = mcu_send_bye_bye();
            ALOGI("ACC off -> SendByeBye() = %d", bye);
            power_log("ACC off, SendByeBye() = %d", bye);
            sleep_screen(fd);
            bye_sent = 1;
        }
        if (off && acc_shutdown && !shutdown_started &&
            acc_off_ticks >= shutdown_ticks) {
            write_boot_state("shutdown_start");
            ALOGI("ACC off for %d s -> power off", shutdown_delay);
            power_log("ACC off for %ds, requesting shutdown", shutdown_delay);
            request_shutdown();
            shutdown_started = 1;
        }
        if (!off && wake_retries < WAKE_RETRIES &&
            ++wake_retry_ticks >= WAKE_RETRY_TICKS) {
            wake_retry_ticks = 0;
            wake_retries++;
            ALOGI("screen wake retry %d", wake_retries);
            power_log("screen wake retry %d", wake_retries);
            wake_screen(fd);
            wake_backlight();
        }
        handle_key(fd, mcu_get_pkey(), "P");
        handle_key(fd, mcu_get_rkey(), "R");
        handle_key(fd, mcu_get_ekey(), "E");
        handle_key(fd, mcu_get_skey(), "S");
        /* Re-read keycode overrides periodically so changes apply without restart. */
        if (ticks % 100 == 0) apply_properties();
        usleep(50000);
    }

    ioctl(fd, UI_DEV_DESTROY);
    close(fd);
    return 0;
}
