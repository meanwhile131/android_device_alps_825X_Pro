/*
 * 825X_Pro: rotate the touchscreen to match the portrait display.
 *
 * The panel is physically mounted 90 degrees relative to the framebuffer and
 * SF_PRIMARY_DISPLAY_ORIENTATION=90 makes portrait the natural (rotation 0)
 * orientation. The raw touch reports landscape coordinates (X 0..max_x,
 * Y 0..raw_y_max), so swap and scale axes to the 768x1024 portrait display.
 */

#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define DEV_INPUT "/dev/input"
#define TOUCH_NAME "mtk-tpd"

/* Portrait display dimensions (after SF_PRIMARY_DISPLAY_ORIENTATION=90). */
#define SCREEN_X_MAX 767
#define SCREEN_Y_MAX 1023

extern int __system_property_get(const char *name, char *value);

static int prop_int(const char *name, int def) {
    char buf[92];
    int n = __system_property_get(name, buf);
    if (n <= 0) return def;
    buf[n] = '\0';
    return atoi(buf);
}

#define BITS_PER_LONG (sizeof(unsigned long) * 8)
#define NBITS(x) (((x) + BITS_PER_LONG - 1) / BITS_PER_LONG)
#define KEY_BITS NBITS(KEY_MAX)
#define ABS_BITS NBITS(ABS_MAX)

static volatile sig_atomic_t running = 1;

static void on_signal(int sig) {
    (void)sig;
    running = 0;
}

static int open_touch(void) {
    DIR *dir = opendir(DEV_INPUT);
    if (!dir) return -1;

    struct dirent *de;
    int fd = -1;
    while ((de = readdir(dir)) != NULL) {
        char path[PATH_MAX], name[128];
        if (strncmp(de->d_name, "event", 5) != 0) continue;
        snprintf(path, sizeof(path), DEV_INPUT "/%s", de->d_name);
        int f = open(path, O_RDWR);
        if (f < 0) continue;
        name[0] = '\0';
        name[sizeof(name) - 1] = '\0';
        if (ioctl(f, EVIOCGNAME(sizeof(name) - 1), name) < 0) name[0] = '\0';
        name[sizeof(name) - 1] = '\0';
        if (strncmp(name, TOUCH_NAME, sizeof(name)) == 0) {
            fd = f;
            break;
        }
        close(f);
    }
    closedir(dir);
    return fd;
}

static int setup_uinput(int src, int disp_max_x, int disp_max_y) {
    int ufd = open("/dev/uinput", O_WRONLY);
    if (ufd < 0) {
        fprintf(stderr, "touch_flip: cannot open /dev/uinput: %s\n", strerror(errno));
        return -1;
    }

    if (ioctl(ufd, UI_SET_EVBIT, EV_SYN) < 0 ||
        ioctl(ufd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(ufd, UI_SET_EVBIT, EV_ABS) < 0) {
        perror("touch_flip: UI_SET_EVBIT");
        goto fail;
    }

    unsigned long keybits[KEY_BITS] = {0};
    if (ioctl(src, EVIOCGBIT(EV_KEY, sizeof(keybits)), keybits) < 0) {
        perror("touch_flip: EVIOCGBIT(EV_KEY)");
        goto fail;
    }
    for (int i = 0; i < KEY_MAX; i++) {
        if (keybits[i / BITS_PER_LONG] & (1UL << (i % BITS_PER_LONG)))
            if (ioctl(ufd, UI_SET_KEYBIT, i) < 0) { perror("UI_SET_KEYBIT"); goto fail; }
    }

    unsigned long absbits[ABS_BITS] = {0};
    if (ioctl(src, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits) < 0) {
        perror("touch_flip: EVIOCGBIT(EV_ABS)");
        goto fail;
    }
    for (int code = 0; code < ABS_MAX; code++) {
        if (!(absbits[code / BITS_PER_LONG] & (1UL << (code % BITS_PER_LONG)))) continue;
        struct uinput_abs_setup setup = {0};
        setup.code = code;
        if (ioctl(src, EVIOCGABS(code), &setup.absinfo) < 0) {
            perror("touch_flip: EVIOCGABS");
            goto fail;
        }
        setup.absinfo.minimum = 0;
        if (code == ABS_X || code == ABS_MT_POSITION_X) {
            setup.absinfo.maximum = disp_max_x;
        } else if (code == ABS_Y || code == ABS_MT_POSITION_Y) {
            setup.absinfo.maximum = disp_max_y;
        }
        if (ioctl(ufd, UI_ABS_SETUP, &setup) < 0) {
            perror("touch_flip: UI_ABS_SETUP");
            goto fail;
        }
    }

    ioctl(ufd, UI_SET_PROPBIT, INPUT_PROP_DIRECT);

    struct uinput_setup usetup;
    memset(&usetup, 0, sizeof(usetup));
    snprintf(usetup.name, UINPUT_MAX_NAME_SIZE, "825X_Pro Touch (rotated)");
    usetup.id.bustype = BUS_HOST;
    usetup.id.vendor = 0x8257;
    usetup.id.product = 0x8257;
    usetup.id.version = 1;
    if (ioctl(ufd, UI_DEV_SETUP, &usetup) < 0) {
        perror("touch_flip: UI_DEV_SETUP");
        goto fail;
    }
    if (ioctl(ufd, UI_DEV_CREATE) < 0) {
        perror("touch_flip: UI_DEV_CREATE");
        goto fail;
    }

    return ufd;

fail:
    close(ufd);
    return -1;
}

static int write_event(int ufd, const struct input_event *ev) {
    for (;;) {
        ssize_t n = write(ufd, ev, sizeof(*ev));
        if (n == (ssize_t)sizeof(*ev)) return 0;
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && errno == EAGAIN) {
            usleep(1000);
            continue;
        }
        return -1;
    }
}

int main(void) {
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);

    int src = -1;
    for (int tries = 0; tries < 100 && running; tries++) {
        src = open_touch();
        if (src >= 0) break;
        usleep(100000);
    }
    if (src < 0) {
        fprintf(stderr, "touch_flip: %s not found\n", TOUCH_NAME);
        return 1;
    }

    struct input_absinfo xinfo;
    if (ioctl(src, EVIOCGABS(ABS_MT_POSITION_X), &xinfo) < 0) {
        perror("touch_flip: EVIOCGABS(X)");
        return 1;
    }
    int max_x = prop_int("persist.touch.raw_xmax", xinfo.maximum);
    int raw_y_max = prop_int("persist.touch.raw_ymax", 607);
    /* xflip inverts raw X (becomes display Y after swap). Default 0: swipe left
     * on the panel maps to swipe up on the portrait display. */
    int xflip = prop_int("persist.touch.xflip", 0);
    /* yflip inverts raw Y (becomes display X after swap). */
    int yflip = prop_int("persist.touch.yflip", 0);
    fprintf(stderr, "touch_flip: raw_xmax=%d raw_ymax=%d xflip=%d yflip=%d (portrait %dx%d)\n",
            max_x, raw_y_max, xflip, yflip, SCREEN_X_MAX + 1, SCREEN_Y_MAX + 1);

    if (ioctl(src, EVIOCGRAB, 1) < 0) {
        perror("touch_flip: EVIOCGRAB");
        return 1;
    }

    int ufd = setup_uinput(src, SCREEN_X_MAX, SCREEN_Y_MAX);
    if (ufd < 0) {
        ioctl(src, EVIOCGRAB, 0);
        return 1;
    }

    fprintf(stderr, "touch_flip: rotating %s to portrait\n", TOUCH_NAME);

    struct input_event ev;
    while (running) {
        ssize_t n = read(src, &ev, sizeof(ev));
        if (n == (ssize_t)sizeof(ev)) {
            if (ev.type == EV_ABS &&
                (ev.code == ABS_X || ev.code == ABS_MT_POSITION_X)) {
                /* raw X -> display Y */
                int v = ev.value;
                if (xflip) v = max_x - v;
                if (v < 0) v = 0;
                if (v > max_x) v = max_x;
                ev.code = (ev.code == ABS_X) ? ABS_Y : ABS_MT_POSITION_Y;
                ev.value = v;
            } else if (ev.type == EV_ABS &&
                       (ev.code == ABS_Y || ev.code == ABS_MT_POSITION_Y)) {
                /* raw Y -> display X (scaled to portrait width) */
                int v = ev.value * SCREEN_X_MAX / raw_y_max;
                if (v < 0) v = 0;
                if (v > SCREEN_X_MAX) v = SCREEN_X_MAX;
                if (yflip) v = SCREEN_X_MAX - v;
                ev.code = (ev.code == ABS_Y) ? ABS_X : ABS_MT_POSITION_X;
                ev.value = v;
            }
            if (write_event(ufd, &ev) != 0) {
                perror("touch_flip: write uinput");
                break;
            }
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else if (n < 0) {
            perror("touch_flip: read");
            break;
        }
    }

    ioctl(ufd, UI_DEV_DESTROY);
    close(ufd);
    ioctl(src, EVIOCGRAB, 0);
    close(src);
    return 0;
}
