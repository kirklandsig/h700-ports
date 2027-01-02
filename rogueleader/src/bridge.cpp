// What the rest of the port asks of its graphics (gfx/gx_bridge.h), on this renderer: the window
// layer for controllers and events (Aurora's core), the screen and the GP thread (gpu.cpp), the
// menu (ui.cpp).
#include "../red_two/src/runtime/gfx/gx_bridge.h"

#include <SDL3/SDL.h>
#include <aurora/aurora.h>
#include <aurora/event.h>

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>

#include "../red_two/src/runtime/hotkeys.h"
#include "../red_two/src/runtime/hw/gx_fifo.h"
#include "../red_two/src/runtime/mods.h"
#include "../red_two/src/runtime/runtime.h"
#include "../red_two/src/runtime/savestate.h"
#include "../red_two/src/runtime/settings.h"
#include "gp.h"
#include "gpu.h"
#include "screen.h"
#include "trace.h"
#include "ui.h"

namespace rt::audio { void deviceEvent(const void* sdlEvent); }

namespace rt::gfx {
namespace {

bool s_enabled = false;
u64 s_lastPollTb = 0;
u64 s_shown = 0;             // pictures the menu and the logs have been told about

void pollEvents() {
    s_lastPollTb = tbNow();
    for (const AuroraEvent* e = aurora_update(); e && e->type != AURORA_NONE; ++e) {
        if (e->type == AURORA_EXIT) {
            logf("gfx", "window closed");
            quitToDesktop();
        }
        if (e->type == AURORA_SDL_EVENT) {
            menuEvent(&e->sdl);
            audio::deviceEvent(&e->sdl);
        }
    }
}

void logCallback(AuroraLogLevel level, const char* module, const char* message, unsigned int len) {
    if (level >= LOG_FATAL) fatal("%s: %.*s", module, int(len), message);
    logf(module, "%.*s", int(len), message);
}

}  // namespace

bool init(int argc, char** argv, std::string& disc, const std::string& discNote) {
    trace_start();
    if (disc.empty()) fatal("no disc image to start%s%s", discNote.empty() ? "" : ": ", discNote.c_str());
    AuroraConfig cfg{};
    cfg.appName = "Red Two";
    static std::string cacheDir;
    if (const char* dir = getenv("R2_CACHE_DIR")) cacheDir = dir;
    else if (mods::dataDirGiven()) cacheDir = mods::userDir() + "cache/";
    else cacheDir = mods::userDir();
    if (!cacheDir.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(cacheDir, ec);
        cfg.cachePath = cacheDir.c_str();
        cfg.userPath = cacheDir.c_str();   // controller and keyboard bindings (input.json) too
    }
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");   // SDL only brings controllers and events
    SDL_SetHint(SDL_HINT_AUTO_UPDATE_JOYSTICKS, "0");  // controllers are updated on the input thread (input.cpp)
    cfg.windowWidth = 720;
    cfg.windowHeight = 720;
    cfg.windowPosX = cfg.windowPosY = -1;
    cfg.logCallback = logCallback;
    cfg.logLevel = LOG_INFO;
    cfg.allowJoystickBackgroundEvents = true;
    aurora_initialize(argc, argv, &cfg);
    applyDisplaySettings();
    input::init(true);
    launcherSetDisc(disc, discNote);
    ui::init();
    if (!gpu::open(cacheDir.empty() ? "." : cacheDir.c_str())) fatal("the screen or the renderer did not start");
    gpu::start();
    s_enabled = true;
    logf("gfx", "renderer up: %dx%d, frame rate %d", screen::width(), screen::height(), settings::get().fps);
    return true;
}

// Once per emulated retrace, on the game's thread.
void vblank() {
    if (!s_enabled) return;
    mark(MARK_GAME_RETRACE, 0);
    hotkeys::tick();   // (before the game's input: a hotkey's buttons are muted for it)
    input::poll();
    if (tbNow() - s_lastPollTb > kTbClock / 40) pollEvents();
    // The menu and the messages are drawn anew with each picture of the game, a tenth of a second
    // without one at the latest.
    static u64 last = 0;
    const u64 made = gpu::pictures_made();
    if (made != s_shown || tbNow() - last > kTbClock / 10) {
        for (; s_shown < made; ++s_shown) diagFramePresented(0, 0);
        last = tbNow();
        ui::frame();
    }
}

u64 frames() { return gpu::pictures_made(); }

std::string stats() {
    const gp::Counts c = gp::counts();
    char b[200];
    snprintf(b, sizeof b, "ring: %llu KB in %llu parts, %llu wakes, %llu kicks, full %llu times for %.1f ms", (unsigned long long)(c.bytes >> 10),
             (unsigned long long)c.sends, (unsigned long long)c.wakes, (unsigned long long)c.kicks, (unsigned long long)c.full_waits,
             double(c.full_ns) / 1e6);
    return b;
}

// The panel's refresh, for the emulated retrace.
int displayRefreshHz() { return int(1e9 / double(screen::refresh_ns()) + 0.5); }
unsigned maxTextureSize() { return 4096; }
double retraceHz() {
    const settings::Settings& s = settings::get();
    const double set = 60000.0 / 1001.0, r = 1e9 / double(screen::refresh_ns());
    return s.vsync && std::abs(r - set) < 1.0 ? r : set;
}
void setMenuTiling(bool) {}   // (for wider screens than the console's)

void gpuDrain() { gp::drain(); }

// Save states: the registers the stream has set are the GP's; it takes them again as commands.
void bridgeSaveState(state::Writer& w) {
    gp::drain();
    w.section("GFX ");
    gpu::save(w);
    gp::save(w);
}
void bridgeLoadState(state::Reader& r) {
    gp::drain();
    r.section("GFX ");
    gpu::load(r);
    gp::load(r);
}
void bridgeAfterLoad() {}

}  // namespace rt::gfx

namespace rt {
double frameRateHz() { return gfx::retraceHz(); }
void presentPaced(bool) {}
}  // namespace rt
