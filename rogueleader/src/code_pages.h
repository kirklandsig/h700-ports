#pragma once

namespace rt {

// Reads the program and its libraries into memory, on a thread of its own, and keeps them there. R2_KEEP_CODE=0: not.
void keep_code_in_memory();

}  // namespace rt
