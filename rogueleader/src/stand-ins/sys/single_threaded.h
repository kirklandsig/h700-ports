// The C++ library asks this variable of glibc's whether the program has only one thread, to count shared pointers more cheaply.
// glibc has it since 2.32 and we build with 2.31. This program always has several.
#pragma once
extern "C" {
[[gnu::visibility("hidden")]] inline char __libc_single_threaded = 0;
}
