// Native 4:3 engine mod for New Super Mario Bros. Wii (SMNE01, USA revision 2).
//
// Retail NSMBW has no full-frame 4:3 camera: when SCGetAspectRatio() is 4:3 (0), EGG::Screen
// letterboxes a 16:9 viewport (640x342) inside the 640x456 EFB and shrinks HUD root panes to
// 0.85x so they fit inside a 330-line scissor. In 4:3 mode we:
//   1. Run every EGG::Screen and EFB/world-to-screen Y conversion at the full 456-line EFB height
//      (zero top/bottom letterbox bars) while keeping EGG::Screen::sTVMode = TV_MODE_4_3 (0) so
//      d2d::Multi_c uses its native 608x456 (4:3) layout canvas and LocationAdjust X anchors.
//   2. Keep dGameCom::GetLayoutScale() at 1.0f (0x8042C59C) and disable the 330-line HUD scissor
//      so World Map and gameplay HUD elements sit at the true top and bottom corners of the 4:3
//      screen at full 1.0x readable size.
//   3. Initialize NSMBW's master 2D stage dimensions (gBaseScreenWidth / gBaseScreenHeight at
//      0x800E8AB0) in exact 4:3 ratio (298.6667 x 224.0 world units = 18.67 x 14.0 tiles at
//      1.0x zoom, vs 408.704 x 224.0 in 16:9). Because dBgGm_c floor/zone clamping, player
//      tracking, multiplayer zoom, updateLookAt, and updateOrtho all share these dimensions,
//      tiles and sprites keep 1:1 square proportions and the bottom of the screen clamps
//      flush to the level floor with zero under-floor artifacts.
//   4. Keep the 3D World Map at its native 16.0 deg vertical FOV (and nw4r::g3d::Camera::Init
//      at 60.0 deg with 4:3 aspect), scaled by an optional handheld camera zoom multiplier
//      (zoom= in saves/options.txt, NSMBW_ZOOM / GCRT_ZOOM, or --zoom).
#include "aspect43.hpp"

#include "gcrt/runtime.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace {

bool g_widescreen = false;
float g_zoom = 1.0f;
std::string g_saves_dir;
std::string g_cli_zoom;

constexpr float kMinZoom = 0.5f;
constexpr float kMaxZoom = 2.0f;

std::uint32_t float_bits(float v) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
}

float scaled_fovy_deg(double base_deg, double zoom) {
    constexpr double kPi = 3.14159265358979323846;
    const double half_rad = (base_deg * 0.5) * (kPi / 180.0);
    return static_cast<float>(2.0 * std::atan(std::tan(half_rad) / zoom) * (180.0 / kPi));
}

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

bool parse_zoom_value(const std::string& raw, float& out) {
    std::string s = trim(raw);
    if (!s.empty() && (s.back() == 'x' || s.back() == 'X')) s.pop_back();
    s = trim(s);
    if (s.empty()) return false;
    char* end = nullptr;
    const float v = std::strtof(s.c_str(), &end);
    if (!end || *end != '\0' || !std::isfinite(v) || v < kMinZoom || v > kMaxZoom) return false;
    out = v;
    return true;
}

void load_saved_zoom(float& out) {
    if (g_saves_dir.empty()) return;
    const std::string path = g_saves_dir + "/options.txt";
    bool has_zoom_doc = false;
    {
        std::ifstream in(path);
        if (in) {
            for (std::string line; std::getline(in, line);) {
                const std::string t = trim(line);
                if (t.empty()) continue;
                std::string lower = t;
                std::transform(lower.begin(), lower.end(), lower.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (lower.find("zoom") != std::string::npos) has_zoom_doc = true;
                if (t[0] == '#') continue;
                const auto eq = t.find('=');
                if (eq == std::string::npos) continue;
                std::string k = trim(lower.substr(0, eq));
                if (k == "zoom" && !parse_zoom_value(t.substr(eq + 1), out)) {
                    gcrt::log("Options: ignored invalid %s in %s (expected %.1f..%.1f)\n",
                              t.c_str(), path.c_str(), kMinZoom, kMaxZoom);
                }
            }
        }
    }
    if (!has_zoom_doc) {
        std::ofstream f(path, std::ios::app);
        if (f) {
            f << "\n# Camera zoom multiplier in 4:3 mode (1.0 = native 14-tile height, 1.15 = closer handheld view):\n"
              << "#zoom=1.0\n";
        }
    }
}

std::uint32_t be32(const std::uint8_t* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3];
}

void put_be32(std::uint8_t* p, std::uint32_t v) {
    p[0] = std::uint8_t(v >> 24);
    p[1] = std::uint8_t(v >> 16);
    p[2] = std::uint8_t(v >> 8);
    p[3] = std::uint8_t(v);
}

void put_be16(std::uint8_t* p, std::uint16_t v) {
    p[0] = std::uint8_t(v >> 8);
    p[1] = std::uint8_t(v);
}

bool dol_file_offset(const std::vector<std::uint8_t>& dol, std::uint32_t va, std::uint32_t size, std::size_t& out) {
    if (dol.size() < 0x100) return false;
    for (int i = 0; i < 18; ++i) {
        const std::uint32_t off = be32(&dol[i * 4]);
        const std::uint32_t addr = be32(&dol[0x48 + i * 4]);
        const std::uint32_t len = be32(&dol[0x90 + i * 4]);
        if (!len) continue;
        if (va >= addr && std::uint64_t(va) + size <= std::uint64_t(addr) + len &&
            std::uint64_t(off) + (va - addr) + size <= dol.size()) {
            out = static_cast<std::size_t>(off) + (va - addr);
            return true;
        }
    }
    return false;
}

bool read_dol32(const std::vector<std::uint8_t>& dol, std::uint32_t va, std::uint32_t& value) {
    std::size_t off = 0;
    if (!dol_file_offset(dol, va, 4, off)) return false;
    value = be32(&dol[off]);
    return true;
}

bool write_dol32(std::vector<std::uint8_t>& dol, std::uint32_t va, std::uint32_t value) {
    std::size_t off = 0;
    if (!dol_file_offset(dol, va, 4, off)) return false;
    put_be32(&dol[off], value);
    return true;
}

bool write_dol16(std::vector<std::uint8_t>& dol, std::uint32_t va, std::uint16_t value) {
    std::size_t off = 0;
    if (!dol_file_offset(dol, va, 2, off)) return false;
    put_be16(&dol[off], value);
    return true;
}

void write_guest16(std::uint32_t va, std::uint16_t value) {
    gcrt::ram_will_write(va & 0x01FFFFFFu, 2);
    gcrt::write16(va, value);
}

void write_guest32(std::uint32_t va, std::uint32_t value) {
    gcrt::ram_will_write(va & 0x01FFFFFFu, 4);
    gcrt::write32(va, value);
}

} // namespace

namespace nsmbw {

void init_options(int& argc, char** argv) {
    if (const char* aspect = std::getenv("NSMBW_ASPECT"); aspect && !std::getenv("GCRT_ASPECT"))
        setenv("GCRT_ASPECT", aspect, 0);
    if (argc >= 3 && argv[2] && argv[2][0] != '-') g_saves_dir = argv[2];

    int out = 1;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--zoom") == 0 && i + 1 < argc) {
            g_cli_zoom = argv[++i];
            continue;
        }
        if (std::strncmp(argv[i], "--zoom=", 7) == 0) {
            g_cli_zoom = argv[i] + 7;
            continue;
        }
        argv[out++] = argv[i];
    }
    argv[out] = nullptr;
    argc = out;
}

void configure_aspect(bool widescreen, int, int) {
    g_widescreen = widescreen;
    float zoom = 1.0f;
    load_saved_zoom(zoom);
    for (const char* env_name : {"GCRT_ZOOM", "NSMBW_ZOOM"}) {
        if (const char* env_val = std::getenv(env_name)) {
            if (!parse_zoom_value(env_val, zoom))
                gcrt::log("%s ignored: %s (expected %.1f..%.1f)\n", env_name, env_val, kMinZoom, kMaxZoom);
        }
    }
    if (!g_cli_zoom.empty() && !parse_zoom_value(g_cli_zoom, zoom)) {
        gcrt::log("--zoom ignored: %s (expected %.1f..%.1f)\n", g_cli_zoom.c_str(), kMinZoom, kMaxZoom);
    }
    g_zoom = zoom;
}

void patch_dol(std::vector<std::uint8_t>& dol, gcrt::DolPatch* meta) {
    if (g_widescreen) return;

    std::uint32_t orig_w = 0, orig_uv = 0;
    if (!read_dol32(dol, 0x800E8ABCu, orig_w) || orig_w != 0x38600198u ||
        !read_dol32(dol, 0x800946D8u, orig_uv) || orig_uv != 0xEFFF002Au) {
        if (meta) gcrt::log("nsmbw: unexpected DOL instructions (%08x, %08x); skipping 4:3 DOL patch\n", orig_w, orig_uv);
        return;
    }

    // 1. Master 2D stage dimensions in exact 4:3 ratio (298.6667 x 224.0 at 1.0x zoom).
    //    Shared across dBgGm_c floor/wall clamping, camera lookahead, multiplayer zoom,
    //    updateLookAt, and updateOrtho so the floor sits flush at the bottom of the screen.
    const float stage_h = 224.0f / g_zoom;
    const float stage_w = stage_h * (4.0f / 3.0f);
    const int stage_w_int = std::clamp(static_cast<int>(std::lround(stage_w)), 64, 4096);
    const int stage_h_int = std::clamp(static_cast<int>(std::lround(stage_h)), 64, 4096);
    write_dol32(dol, 0x800E8ABCu, 0x38600000u | static_cast<std::uint32_t>(stage_w_int & 0xFFFF));
    write_dol32(dol, 0x800E8AC4u, 0x38000000u | static_cast<std::uint32_t>(stage_h_int & 0xFFFF));
    write_dol32(dol, 0x8042CD78u, float_bits(stage_w));
    write_dol32(dol, 0x8042CD7Cu, float_bits(stage_h));

    // 2. HUD positioning & scale: keep dGameCom::GetLayoutScale() at 1.0f (instead of retail
    //    0.85f letterbox shrink) and disable the 330-line 4:3 letterbox HUD scissor so HUD
    //    elements sit at the true top and bottom corners of the 608x456 4:3 canvas.
    write_dol32(dol, 0x8042C59Cu, 0x3F800000u);   // 1.0f layout scale
    write_dol32(dol, 0x8000713Cu, 0x38000000u);   // li r0, 0 (d2d::Multi_c::draw: no scissor)
    write_dol32(dol, 0x800105F4u, 0x38000001u);   // li r0, 1 (skip World Map 330px scissor setup)

    // 3. Full 456-line EFB viewport & world-to-screen Y conversions (no letterbox bars).
    write_dol32(dol, 0x8008A400u, 0x38600001u);   // li r3, 1 (root EGG::Screen uses full 456 lines)
    write_dol32(dol, 0x800946D8u, 0x60000000u);   // nop (remove +0.114035 top letterbox UV inset)
    write_dol32(dol, 0x800946E4u, 0x60000000u);   // nop (remove -0.114035 bottom letterbox UV inset)
    write_dol32(dol, 0x800B341Cu, 0x38600001u);   // li r3, 1 (dGameCom Y scale uses 456-line EFB)
    write_dol32(dol, 0x800E259Cu, 0x38000001u);   // li r0, 1 (Get3DViewportSize: non-letterboxed)
    write_dol16(dol, 0x800E25AEu, 0xA9E0u);       // 608.0f 4:3 width
    write_dol16(dol, 0x800E25B2u, 0x000Cu);       // 456.0f 4:3 height
    write_dol32(dol, 0x800E27DCu, 0x38000001u);   // li r0, 1 (Get3DLetterboxYOffset = 0.0f)
    write_dol32(dol, 0x800E28F4u, 0x38600001u);   // li r3, 1 (GetEFBViewportSize = 640x456)

    // 4. Default nw4r::g3d::Camera::Init 4:3 aspect & vertical FOV (60.0 deg at 1.0x zoom).
    const std::uint32_t cam_fov_bits =
        std::abs(g_zoom - 1.0f) < 1e-4f ? 0x42700000u : float_bits(scaled_fovy_deg(60.0, g_zoom));
    write_dol32(dol, 0x8042E700u, 0x3FAAAAABu);   // 4.0f / 3.0f
    write_dol32(dol, 0x8042E6FCu, cam_fov_bits);

    if (meta) {
        gcrt::log("nsmbw: enabled native 4:3 DOL patches (zoom %.2fx, stage %.2fx%.2f)\n",
                  g_zoom, stage_w, stage_h);
    }
}

void patch_module(std::uint32_t id, std::uint32_t info, std::uint32_t text_address, std::uint32_t text_size,
                  std::vector<std::uint32_t>&) {
    if (g_widescreen) return;
    // d_basesNP.rel is the ~1.86 MiB gameplay/scene REL module.
    if (!text_address || text_size < 0x180000u) return;

    constexpr std::uint32_t kOffOrthoMul = 0x1ABE2Cu;
    constexpr std::uint32_t kOffWmCheck = 0x1C4240u;
    constexpr std::uint32_t kGap = kOffWmCheck - kOffOrthoMul;    // 0x18414
    constexpr std::uint32_t kExpectedOrthoInsn = 0xEFE100B2u;     // fmuls f31, f1, f2
    constexpr std::uint32_t kExpectedCheckInsn = 0x5460063Fu;     // rlwinm. r0, r3, 0, 24, 31

    auto matches_base = [&](std::uint32_t base) -> bool {
        const std::uint32_t ortho_pc = base + kOffOrthoMul;
        const std::uint32_t wm_pc = base + kOffWmCheck;
        if (ortho_pc < text_address || wm_pc + 0x18u > text_address + text_size) return false;
        return gcrt::read32(ortho_pc) == kExpectedOrthoInsn && gcrt::read32(wm_pc) == kExpectedCheckInsn;
    };

    std::uint32_t base = 0;
    const std::uint32_t po = gcrt::read32(0x800030C8u);   // __OSModuleInfoList.head (d_profileNP.rel)
    if (po >= 0x80000000u && po < 0x81600000u) {
        // SMNE01 rev 2 shifts d_basesNP symbols in this region by +0x10 relative to po (+0x0 in rev 1).
        for (int delta : {0x10, 0x00}) {
            const std::uint32_t candidate = static_cast<std::uint32_t>(static_cast<std::int64_t>(po) + delta);
            if (matches_base(candidate)) {
                base = candidate;
                break;
            }
        }
    }
    if (!base) {
        // Heap-independent scan across d_basesNP.text using the dual 64-bit instruction signature.
        for (std::uint32_t pc = text_address; pc + kGap + 0x18u <= text_address + text_size; pc += 4u) {
            if (gcrt::read32(pc) == kExpectedOrthoInsn && gcrt::read32(pc + kGap) == kExpectedCheckInsn) {
                base = pc - kOffOrthoMul;
                break;
            }
        }
    }
    if (!base) {
        gcrt::log("nsmbw: could not locate 4:3 patch sites in module %u at %08x\n", id, info);
        return;
    }

    // 1. 3D World Map EGG::Screen viewports: full 608x456 (4:3) height with zero letterbox bars.
    write_guest16(base + 0x1C424Au, 0x001Cu);
    write_guest16(base + 0x1C4252u, 0x0018u);

    // 2. Secondary 2D scene ortho EGG::Screen viewport: non-letterboxed 608x456 (4:3) canvas.
    if (gcrt::read32(base + 0x1AD79Cu) == kExpectedCheckInsn &&
        (gcrt::read32(base + 0x1AD974u) & 0xFFFF0000u) == 0xC0610000u) {
        write_guest32(base + 0x1AD798u, 0x38600001u);   // li r3, 1
        write_guest16(base + 0x1AD976u, 0x0040u);       // 608.0f 4:3 width
    }

    // 3. REL world-to-screen Y helper: divide by full 456-line EFB height instead of 350.77 letterbox.
    if (gcrt::read32(base + 0x15D618u) == kExpectedCheckInsn) {
        write_guest32(base + 0x15D614u, 0x38600001u);   // li r3, 1
    }

    // 4. 3D World Map vertical FOV (retail 16.0 deg at base + 0x2266D8, preceded by 2400.0f at +0x2266D0).
    const float wm_fov = std::abs(g_zoom - 1.0f) < 1e-4f ? 16.0f : scaled_fovy_deg(16.0, g_zoom);
    if (gcrt::read32(base + 0x2266D0u) == 0x45160000u) {
        write_guest32(base + 0x2266D8u, float_bits(wm_fov));
    }

    gcrt::log("nsmbw: enabled native 4:3 d_basesNP patches (module %u, base %08x, world map FOV %.2f deg)\n",
              id, base, wm_fov);
}

void on_retrace(std::uint64_t) {
    if (g_widescreen) return;
    // Keep EGG::Screen::sTVMode (0x8042AF08) on TV_MODE_4_3 (0 -> 608x456 layout canvas)
    // if anything ever switched it to TV_MODE_16_9 (1). Never read 0x80396319, which was
    // a Dolphin-specific SYSCONF buffer offset that does not match Starlet's SYSCONF layout.
    if (gcrt::read32(0x8042AF08u) == 1u) write_guest32(0x8042AF08u, 0u);
}

} // namespace nsmbw
