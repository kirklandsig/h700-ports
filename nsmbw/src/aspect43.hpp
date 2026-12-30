// Native 4:3 engine mod for New Super Mario Bros. Wii (SMNE01, USA revision 2).
#pragma once

#include "gcrt/frontend.hpp"

#include <cstdint>
#include <vector>

namespace nsmbw {

void init_options(int& argc, char** argv);
void configure_aspect(bool widescreen, int width, int height);
void patch_dol(std::vector<std::uint8_t>& dol, gcrt::DolPatch* meta);
void patch_module(std::uint32_t id, std::uint32_t info, std::uint32_t text_address, std::uint32_t text_size,
                  std::vector<std::uint32_t>& exact_containing);
void on_retrace(std::uint64_t field);

} // namespace nsmbw
