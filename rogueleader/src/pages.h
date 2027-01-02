// Which pages of the game's memory were written since somebody last looked.
//
// The renderer keeps what it made from the game's textures and models. To know that the bytes
// are still the same without reading them, it asks for the generation of their pages: a page is
// write-protected when asked about, and the first write to it afterwards faults, takes the
// protection away and is noted. Pages the game writes all the time are left alone (generation 0:
// the caller compares bytes).
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rt::pages {

void init(uint8_t* cached, uint8_t* uncached, size_t bytes);  // the two views of the same memory
bool fault(const void* address);     // from the signal handler: true if the write may be tried again
uint64_t generation(uint32_t physical, uint32_t size);        // of the newest page; 0: unknown
size_t generations(uint32_t physical, uint32_t size, std::vector<uint64_t>& out);  // each page's; returns the page size
void will_write(const void* address, size_t size);            // before a system call writes there (it would fail)
uint64_t faults();
uint64_t epoch();                    // stays the same while no page that was asked about is written

// A third view, page by page: the game's virtual region, whose pages each show a page of its memory (vm.cpp).
void region(uint8_t* at, size_t bytes);
bool show(size_t page, size_t frame, bool writable, int fd);  // that page of the region is this page of the memory (fd)
bool hide(size_t first, size_t pages);                        // and none any more: an access faults

}  // namespace rt::pages
