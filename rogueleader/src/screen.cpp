// The handheld's screen (screen.h).
//
// The driver shows a finished picture with one call, FBIOPAN_DISPLAY, on a thread of its own. It
// returns at the refresh from which the picture is seen. The ioctl below stands before the C
// library's (the program is first in the search order; it is linked with -rdynamic), so this
// file decides when a picture may appear and knows when it did.
//
// That thread of the driver also hands the GPU its work and hears what is done. While it waited here for a
// picture's time, 31 of 33 ms, the GPU got nothing new, and nobody learned what it had finished. So it only
// leaves its wish and goes on, and a thread of our own waits and makes the call. The driver then counts the
// buffer of the picture before as free although it is still seen: before the GL thread draws into the
// window, it waits until its buffer has left the screen (window_free).
#include "screen.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl31.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <cerrno>
#include <cstdarg>
#include <cstdlib>

#include "../red_two/src/runtime/runtime.h"
#include "code_pages.h"
#include "os.h"
#include "trace.h"

namespace rt::screen {
namespace {

struct { unsigned short width, height; } window{720, 720};   // Mali's fbdev_window
EGLDisplay display = EGL_NO_DISPLAY;
EGLSurface surface = EGL_NO_SURFACE;
EGLContext context = EGL_NO_CONTEXT;

std::atomic<int> stay{1};
std::atomic<u64> stays[16];           // of the last pictures: number << 32 | how many refreshes it stays
std::atomic<u32> seen_pictures{0}, late_pictures{0};
std::atomic<u64> late_flags{0};      // a bit for each of the last 64 pictures, the newest lowest: it came late
std::atomic<s64> least_spare{INT64_MAX};
std::atomic<u32> changed{0};          // a word to sleep on: a picture was seen

// The panel's refreshes: base + n * period.
pthread_mutex_t panel = PTHREAD_MUTEX_INITIALIZER;
s64 base = 0, period = 0;
int trust = 0;                        // calls in a row that returned where a refresh was expected, up to 32

void sleep_to(s64 ns) {
    const timespec t{time_t(ns / 1000000000), long(ns % 1000000000)};
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, nullptr) == EINTR) {}
}
s64 divide_near(s64 a, s64 b) { return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b); }

// A call returned at NS: the refresh's number.
s64 refresh_seen(s64 ns) {
    pthread_mutex_lock(&panel);
    if (!base) base = ns;
    const s64 n = divide_near(ns - base, period), off = ns - base - n * period;
    if (llabs(off) < 1500000) {
        // (a return is late by the time the thread took to wake, never early)
        base += off < 0 ? off / 2 : off / 64;
        if (trust < 32) trust++;
    } else if (!trust || !--trust) {
        base = ns - n * period;
        trust = 0;
    }
    pthread_mutex_unlock(&panel);
    return n;
}

void measure(const fb_var_screeninfo* v) {
    const double dots = double(v->xres + v->left_margin + v->right_margin + v->hsync_len) *
                        (v->yres + v->upper_margin + v->lower_margin + v->vsync_len);
    s64 p = s64(dots * v->pixclock / 1000);
    if (p < 6000000 || p > 25000000) p = 16666667;
    period = p;
}

// ready: when the driver asked for it.
int show(int fd, fb_var_screeninfo* v, s64 ready) {
    static s64 last;                  // the refresh the last picture appeared at
    static unsigned count, held, longer;
    // (what was set when the picture was made: its movement was worked out for that)
    const u32 number = seen_pictures.load(std::memory_order_relaxed) + 1;
    const u64 known = stays[number % 16].load(std::memory_order_acquire);
    const int steps = u32(known >> 32) == number ? int(u32(known)) : stay.load(std::memory_order_relaxed);
    if (!count) {
        char name[20] = "";
        prctl(PR_GET_NAME, name, 0, 0, 0);
        logf("screen", "the panel's refresh is %.4f ms, shown by thread %s", double(period) / 1e6, name);
    }
    if (steps > 1) {
        pthread_mutex_lock(&panel);
        // the call shows the picture at the next refresh: it waits until that is the right one
        const s64 at = trust >= 8 ? base + (last + steps - 1) * period + 400000 : 0;
        pthread_mutex_unlock(&panel);
        const s64 now = s64(now_ns());
        // (what this picture had in hand; one that comes late has less than nothing)
        if (at && at - ready < least_spare.load(std::memory_order_relaxed)) least_spare.store(at - ready, std::memory_order_relaxed);
        if (at > now && at - now < 60000000) {
            held++;
            mark(MARK_FLIP_HELD, 0);
            sleep_to(at);
        }
    }
    mark(MARK_FLIP, v->yoffset);
    const int result = int(syscall(SYS_ioctl, fd, FBIOPAN_DISPLAY, v));
    mark(MARK_FLIPPED, v->yoffset);
    const s64 n = refresh_seen(s64(now_ns()));
    const bool late = n > last + steps;
    if (late) longer++, late_pictures.fetch_add(1, std::memory_order_relaxed);
    late_flags.store(late_flags.load(std::memory_order_relaxed) << 1 | late, std::memory_order_relaxed);
    last = n;
    seen_pictures.fetch_add(1);
    changed.fetch_add(1);
    futex_wake(changed);
    if (!(++count % 600)) {
        logf("screen", "%u pictures, %u held for their time, %u longer than %d refresh%s, trust %d", count, held, longer, steps,
             steps > 1 ? "es" : "", trust);
        held = longer = 0;
    }
    return result;
}

struct Wish { int fd; fb_var_screeninfo mode; s64 at; } wishes[8];
std::atomic<u32> wished{0}, granted{0};   // the first is a word to sleep on
bool own_thread = false;
void* panel_thread(void*) {
    prctl(PR_SET_NAME, "panel", 0, 0, 0);
    for (u32 n = 0;; ++n) {
        while (wished.load(std::memory_order_acquire) == n) futex_wait(wished, n);
        Wish& w = wishes[n % 8];
        static int refused = 0;
        if (show(w.fd, &w.mode, w.at) && refused++ < 10) logf("screen", "the screen does not take a picture (%d)", errno);
        granted.store(n + 1, std::memory_order_release);
    }
    return nullptr;
}

// The driver takes as many buffers as the screen's memory has pictures' rows. With two, the last
// step of a picture (its copy to the screen) waits until the one before it is seen.
u32 buffers = 2;
fb_var_screeninfo old_mode;
bool changed_mode = false;
void screens(int want) {
    const int fd = ::open("/dev/fb0", O_RDWR | O_CLOEXEC);
    if (fd < 0) return;
    fb_var_screeninfo v;
    fb_fix_screeninfo f;
    if (!want) {
        if (changed_mode && !syscall(SYS_ioctl, fd, FBIOPUT_VSCREENINFO, &old_mode)) changed_mode = false;
    } else if (!syscall(SYS_ioctl, fd, FBIOGET_VSCREENINFO, &v) && !syscall(SYS_ioctl, fd, FBIOGET_FSCREENINFO, &f) && v.yres) {
        window.width = static_cast<unsigned short>(v.xres);
        window.height = static_cast<unsigned short>(v.yres);
        measure(&v);
        if (v.yres_virtual < v.yres * unsigned(want) && u64(v.yres) * want * f.line_length <= f.smem_len) {
            old_mode = v;
            v.yres_virtual = v.yres * want;
            changed_mode = !syscall(SYS_ioctl, fd, FBIOPUT_VSCREENINFO, &v);
            if (syscall(SYS_ioctl, fd, FBIOGET_VSCREENINFO, &v)) v = old_mode;     // (what it is now)
        }
        buffers = std::max(2u, v.yres_virtual / v.yres);
        logf("screen", "%ux%u, %u pictures fit in its memory%s", v.xres, v.yres, buffers, changed_mode ? " now" : "");
    }
    ::close(fd);
}

// For the trace: when the GPU is done with each picture. A thread of its own waits for the end of what the GL thread gave it.
struct Watch {
    PFNEGLCREATESYNCKHRPROC make = reinterpret_cast<PFNEGLCREATESYNCKHRPROC>(eglGetProcAddress("eglCreateSyncKHR"));
    PFNEGLDESTROYSYNCKHRPROC drop = reinterpret_cast<PFNEGLDESTROYSYNCKHRPROC>(eglGetProcAddress("eglDestroySyncKHR"));
    PFNEGLCLIENTWAITSYNCKHRPROC wait = reinterpret_cast<PFNEGLCLIENTWAITSYNCKHRPROC>(eglGetProcAddress("eglClientWaitSyncKHR"));
    std::atomic<EGLSyncKHR> ends[16]{};
    unsigned put = 0;
    pthread_t thread;
    bool on = g_marks && make && drop && wait && !pthread_create(&thread, nullptr, run, this);
    static void* run(void* p) {
        Watch& w = *static_cast<Watch*>(p);
        prctl(PR_SET_NAME, "watch", 0, 0, 0);
        for (unsigned n = 0;; ++n) {
            EGLSyncKHR end;
            while (!(end = w.ends[n % 16].load(std::memory_order_acquire))) usleep(500);
            w.wait(display, end, 0, EGL_FOREVER_KHR);
            mark(MARK_GPU_DONE, n);
            w.ends[n % 16].store(nullptr, std::memory_order_release);
            w.drop(display, end);
        }
        return nullptr;
    }
    void picture() {
        if (!on || ends[put % 16].load(std::memory_order_acquire)) return;
        ends[put++ % 16].store(make(display, EGL_SYNC_FENCE_KHR, nullptr), std::memory_order_release);
    }
};

}  // namespace

int shown_by_driver(int fd, void* mode) {
    const auto* v = static_cast<const fb_var_screeninfo*>(mode);
    if (!own_thread) return show(fd, static_cast<fb_var_screeninfo*>(mode), s64(now_ns()));
    const u32 n = wished.load(std::memory_order_relaxed);
    while (n - granted.load(std::memory_order_acquire) >= 8) usleep(1000);   // (never: the GL thread waits long before)
    wishes[n % 8] = {fd, *v, s64(now_ns())};
    wished.store(n + 1, std::memory_order_release);
    futex_wake(wished);
    return 0;
}

bool open() {
    screens(env_int("RL_SCREENS", 3));
    pthread_t thread;
    own_thread = env_int("RL_PANEL_THREAD", 1) && !pthread_create(&thread, nullptr, panel_thread, nullptr);
    if (!period) period = 16666667;
    const EGLint want[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8,
                           EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 0, EGL_STENCIL_SIZE, 0, EGL_NONE};
    const EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLint major = 0, minor = 0, found = 0;
    EGLConfig config = nullptr;
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, &major, &minor) || !eglBindAPI(EGL_OPENGL_ES_API) ||
        !eglChooseConfig(display, want, &config, 1, &found) || !found) {
        logf("screen", "no EGL display (%x)", eglGetError());
        return false;
    }
    surface = eglCreateWindowSurface(display, config, EGLNativeWindowType(&window), nullptr);
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, version);
    if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT || !eglMakeCurrent(display, surface, surface, context)) {
        logf("screen", "no EGL surface or context (%x)", eglGetError());
        return false;
    }
    logf("screen", "EGL %d.%d, %s, %s", major, minor, glGetString(GL_RENDERER), glGetString(GL_VERSION));
    keep_code_in_memory();   // (the driver is loaded now)
    return true;
}
void release() { eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT); }
void bind() {
    eglBindAPI(EGL_OPENGL_ES_API);
    if (!eglMakeCurrent(display, surface, surface, context)) fatal("the GL thread cannot have the screen (%x)", eglGetError());
}
void restore() { screens(0); }
u32 swaps = 0;     // GL thread
void window_free() {
    if (!own_thread) return;
    glFlush();      // (the GPU works on the picture meanwhile)
    static u32 lost = 0;     // swaps that showed nothing
    if (s32(swaps - lost - seen_pictures.load()) < 0) lost = swaps - seen_pictures.load();
    mark(MARK_GL_FENCE, 0);
    // The next buffer is that of buffers pictures ago, which is seen until the one after it is.
    for (u32 shown = granted.load(); !wait_seen(swaps - lost, buffers - 1, 1000);) {
        const u32 now = granted.load();
        // (only when nothing at all is on its way: a slow picture still comes)
        if (now == shown && now == wished.load()) {
            lost = swaps - seen_pictures.load();
            logf("screen", "a picture never appeared");
            break;
        }
        shown = now;
    }
    mark(MARK_GL_FENCED, 0);
}
void swap() {
    mark(MARK_GL_SWAP, 0);
    static Watch watch;
    watch.picture();
    if (eglSwapBuffers(display, surface)) ++swaps;
    else logf("screen", "eglSwapBuffers failed (%x)", eglGetError());
    mark(MARK_GL_SWAPPED, 0);
    mark_threads();
}
int width() { return window.width; }
int height() { return window.height; }

s64 refresh_ns() { return period ? period : 16666667; }
void set_steps(int refreshes) { stay.store(refreshes, std::memory_order_relaxed); }
int steps() { return stay.load(std::memory_order_relaxed); }
void made(u32 number) { stays[number % 16].store(u64(number) << 32 | u32(steps()), std::memory_order_release); }
u32 pictures_seen() { return seen_pictures.load(); }
u32 pictures_late() { return late_pictures.load(std::memory_order_relaxed); }
unsigned late_of_last(unsigned pictures) {
    const u64 flags = late_flags.load(std::memory_order_relaxed);
    return unsigned(std::popcount(pictures >= 64 ? flags : flags & ((u64(1) << pictures) - 1)));
}
s64 spare_ns() { return least_spare.exchange(INT64_MAX, std::memory_order_relaxed); }

bool wait_seen(u32 begun, u32 ahead, long most_ms, void (*meanwhile)(void*), void* what) {
    const s64 end = s64(now_ns()) + s64(most_ms) * 1000000;
    for (;;) {
        const u32 word = changed.load();
        if (s32(begun - seen_pictures.load()) < s32(ahead)) return true;
        const s64 left = end - s64(now_ns());
        if (left <= 0) return false;
        const timespec t{0, long(left < 5000000 ? left : 5000000)};
        futex_wait(changed, word, &t);
        if (meanwhile) meanwhile(what);
    }
}

}  // namespace rt::screen

// All ioctl calls of the process come through here.
extern "C" int ioctl(int fd, unsigned long request, ...) noexcept {
    va_list list;
    va_start(list, request);
    void* const argument = va_arg(list, void*);
    va_end(list);
    if (request == FBIOPAN_DISPLAY) return rt::screen::shown_by_driver(fd, argument);
    return int(syscall(SYS_ioctl, fd, request, argument));
}
