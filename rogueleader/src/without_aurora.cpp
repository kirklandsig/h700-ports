// Settings and features of the desktop port's renderer that the shared code still names. None of
// them exists on this renderer: the handheld shows the console's 4:3 picture, and texture packs
// do not fit its memory.
#include <aurora/aurora.h>
#include <aurora/gfx.h>
#include <dolphin/gx.h>
#include <aurora/texture.hpp>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/vi.h>

extern "C" {
void AuroraSetDisplayAspect(float) {}
void AuroraSetWidenedAspects(const float*, u32) {}
void AuroraSetHudAnchoring(bool) {}
void AuroraSetHudAnchorWidth(float) {}
void AuroraSetLetterboxFill(bool) {}
void AuroraSetUberShaders(int) {}
void AuroraSetForcedAnisotropy(uint16_t) {}
void AuroraGetRenderSize(u32* width, u32* height) {
    if (width) *width = 640;
    if (height) *height = 480;
}
void aurora_enable_vsync(bool) {}
void VISetFrameBufferScale(float) {}
}

namespace aurora::texture {
ReplacementRegistration register_replacement(ReplacementKey, RawTextureReplacement, ReplacementOptions) { return {}; }
void unregister_replacement(const ReplacementRegistration&) {}
void unregister_replacements(std::span<const ReplacementRegistration>) {}
void unregister_replacements(const ReplacementGroup&) {}
void set_replacement_priority_floor(int32_t) {}
ReplacementGroup load_replacement_directory(const std::filesystem::path&, ReplacementOptions) { return {}; }
void prefetch_replacements(uint64_t) {}
void clear_prefetched_replacements() {}
}  // namespace aurora::texture

// (red_two/src/runtime/mods.cpp logs these counters: 18 numbers)
namespace aurora::gx {
struct TextureStats { uint64_t numbers[18]; };
const TextureStats& texture_stats() noexcept {
    static const TextureStats none{};
    return none;
}
}  // namespace aurora::gx

#include "../aurora/lib/internal.hpp"
#include "../aurora/lib/dolphin/vi/vi_internal.hpp"
namespace aurora::vi {
Vec2<uint32_t> configured_fb_size() noexcept { return {720, 720}; }
}  // namespace aurora::vi
