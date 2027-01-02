// The sum of a file. The one with the game's code ends with the sum of all before it (maker/prepare.cpp), and it is only used when that
// fits (game_code.cpp): the card may be damaged, or the power may have gone while it was written.
#pragma once
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#define XXH_INLINE_ALL
#include <xxhash.h>

// of the first SIZE bytes of the open file F; false if they cannot be read
inline bool sum_of(int f, off_t size, uint64_t& sum) {
    std::vector<char> b(1 << 18);
    XXH3_state_t* state = XXH3_createState();
    XXH3_64bits_reset(state);
    off_t at = 0;
    for (ssize_t n; at < size && (n = pread(f, b.data(), size_t(std::min(off_t(b.size()), size - at)), at)) > 0; at += n) XXH3_64bits_update(state, b.data(), size_t(n));
    sum = XXH3_64bits_digest(state);
    XXH3_freeState(state);
    return at == size;
}
inline bool is_whole(int f) {
    struct stat s;
    uint64_t sum, end;
    const off_t rest = fstat(f, &s) ? 0 : s.st_size - off_t(sizeof end);
    return rest > 0 && pread(f, &end, sizeof end, rest) == ssize_t(sizeof end) && sum_of(f, rest, sum) && sum == end;
}
