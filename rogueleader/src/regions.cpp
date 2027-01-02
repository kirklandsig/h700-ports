// Which of the game's versions there is code for (red_two's build writes this file): the American one (game_code.cpp).
#include "table.h"

namespace rt {
extern RegionCode g_region_GSWE64;
const RegionCode* const g_regions[] = {&g_region_GSWE64, nullptr};
}  // namespace rt
