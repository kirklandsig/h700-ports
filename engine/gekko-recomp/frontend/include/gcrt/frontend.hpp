// SDL2 + OpenGL ES 3.1 frontend shared by the recompiled ports.
#pragma once

#include "gcrt/program.hpp"

#include <cstdint>
#include <vector>

namespace gcrt {

struct DolPatch {
    struct HleStub {
        std::uint32_t address = 0, size = 4;
        const char* hle = nullptr;
    };
    std::vector<HleStub> stubs;
    std::vector<std::uint32_t> exact_containing;
};

// What the player's controllers are to the game. Up to four: the first is always there, the others once connected.
enum class Controls {
    // GameCube controllers with A south, B west, X east, Y north (Wii: and the first is Wii Remote 1 too, BootOptions::remotes).
    standard,
    // GameCube controllers with A, B, X and Y where a Nintendo-layout handheld has them; no Wii Remotes.
    gamecube_by_label,
    // Wii Remotes held sideways (remote_from_pad); no GameCube controllers.
    remotes_sideways,
};

struct GameInfo {
    const char* title;      // window title and log name
    int efb_height;         // the game's EFB frame height (render mode efbHeight)
    Program program;        // the game's code (linked_program() in compiled builds)
    // Without program: the function list and configuration the frontend translates the
    // disc's executable with at first launch (paths relative to the working directory).
    // Without a function list the functions are found in the executable.
    const char* symbols = nullptr;
    const char* config = nullptr;
    // The SHA-1 of the only executable these fit, in hex, and what to call that disc: another is refused.
    const char* dol_sha1 = nullptr;
    const char* disc_name = nullptr;
    Controls controls = Controls::standard;
    // Game thread, at every retrace after input is polled; guest RAM is consistent here.
    void (*retrace)(std::uint64_t field) = nullptr;
    // Once the overlay is up, on the GL thread with the overlay's lock held: sbc-port-overlay
    // calls such as spo_screen_open are allowed. Not called without the overlay.
    void (*overlay_ready)() = nullptr;
    // At most this many frames drawn per second and at most every second one, game logic at its
    // own rate; 0 draws all (StarletOptions::draw_rate). --draw-rate N overrides it.
    unsigned draw_rate = 0;
    // BootOptions::retrace_wait: a late frame costs its overrun, not a whole field.
    // GCRT_VI=lock turns it off.
    std::uint32_t retrace_wait = 0;
    // GlesLimits::queued_tasks; 0 keeps Starlet's default. Deeper queues ride out slow frames at
    // the cost of input lag.
    unsigned queued_tasks = 0;
    // Called once the display size and aspect setting (widescreen = 16:9, !widescreen = 4:3) are known.
    void (*configure_aspect)(bool widescreen, int width, int height) = nullptr;
    // Mutates the DOL before translation and guest-RAM boot loading; meta is populated for translation.
    void (*patch_dol)(std::vector<std::uint8_t>& dol, DolPatch* meta) = nullptr;
    // Mutates a linked REL module in guest RAM before its code key is hashed and translated.
    void (*patch_module)(std::uint32_t id, std::uint32_t info, std::uint32_t text_address, std::uint32_t text_size,
                         std::vector<std::uint32_t>& exact_containing) = nullptr;
};

// Command line:
//   DISC SAVES SHADER_CACHE [--seconds S] [--capture DIR] [--capture-every N] [--windowed]
//   [--aspect auto|4:3|16:9|W:H] [--input SCRIPT] [--profile]
// Returns the process exit status.
int run_frontend(const GameInfo&, int argc, char** argv);

} // namespace gcrt
