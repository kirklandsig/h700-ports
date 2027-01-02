// stream.h: the command stream is read, and taken up again after a command that cannot be read
#pragma once
#include <cstddef>
#include <cstdint>

#include "starlet/gx/decoder.hpp"

namespace stream {

// After a command that cannot be read nobody knows where the next one begins. The stream is taken up again behind the picture's
// "draw done": the game waits for that one, and without it would wait for ever. This returns where it ends. `met` are its bytes
// met so far, also in what came before (5: all of them).
inline const std::uint8_t* picture_end(const std::uint8_t* at, const std::uint8_t* end, int& met) {
    static constexpr std::uint8_t done[] = {0x61, 0x45, 0, 0, 2};
    for (; at != end && met != 5; ++at) met = *at == done[met] ? met + 1 : *at == done[0];
    return at;
}

// A batch of the stream, cut anywhere. `lost`: -1, or the bytes of the draw done met since the stream could not be read.
// failed(status, where in the batch the decoder began); ended(): what was begun before the draw done is given up.
template <class Failed, class Ended>
void read(starlet::gx::Decoder& decoder, starlet::gx::ByteView batch, int& lost, Failed failed, Ended ended) {
    const auto finish = [&] {
        static constexpr std::uint8_t commands[] = {0x61, 0xFE, 0xFF, 0xFF, 0xFF, 0x61, 0x45, 0, 0, 2};   // (no mask left over for the register)
        ended();
        decoder.feed({commands, sizeof commands});
    };
    for (std::size_t at = 0; at < batch.size;) {
        if (lost >= 0) {
            at = picture_end(batch.data + at, batch.data + batch.size, lost) - batch.data;
            if (lost == 5) finish(), lost = -1;
            continue;
        }
        const auto status = decoder.feed({batch.data + at, batch.size - at});
        if (status) return;
        failed(status, at);
        if (!status.resume) {
            lost = 0;
            const auto begun = decoder.unfinished();      // (of a command that began in an earlier batch)
            picture_end(begun.data, begun.data + begun.size, lost);
        }
        decoder.recover();
        if (lost == 5) finish(), lost = 0;
        at += status.resume ? status.resume : status.at;
    }
}

}  // namespace stream
