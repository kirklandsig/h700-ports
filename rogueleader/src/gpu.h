// The renderer behind the GP thread (gpu.cpp).
#pragma once
#include "../red_two/src/runtime/ctx.h"
#include "../red_two/src/runtime/savestate.h"

namespace rt::gpu {
bool open(const char* cache_folder);   // the screen and the renderer; builds the shaders known from earlier runs
void start();                          // the GP thread
u64 pictures_made();                   // pictures handed to the GL thread
void save(state::Writer& w);           // the registers and palettes the stream has set, while nothing runs (gp::drain)
void load(state::Reader& r);
}  // namespace rt::gpu
