#pragma once

#include <VWClient/Plates/Paper.hpp>

#import <Metal/Metal.h>
#include <simd/simd.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// Writes short texts into pictures that the graphics chip can read. It works in the
/// background, as the first text in a new script takes longer than a frame: its font has to
/// be loaded.
class PlateInk {
public:
    /// At most one picture for each of `count` texts, in smaller sizes too. They are made when
    /// there is something to write, as few people are near most of the time.
    PlateInk(id<MTLDevice> device, Paper paper, std::size_t count);

    /// Writes over what `picture` held, which the chip must not be reading. A text that is
    /// too long ends in dots.
    void start(const std::string& text, std::size_t picture);

    /// How much of the width and height the text takes, around the middle. Empty until it
    /// is written.
    [[nodiscard]] std::optional<simd_float2> used(std::size_t picture) const;

    /// Holds every text of which used() knows. Nil before the first one.
    [[nodiscard]] id<MTLTexture> pictures() const;

private:
    /// Shared with the background, which may outlive this.
    struct Progress {
        struct Picture {
            /// Grows with each text, so that only the last one counts.
            std::uint64_t text = 0;
            std::optional<simd_float2> used;
        };

        std::mutex mutex;
        std::vector<Picture> pictures;
        /// Only the queue replaces it.
        id<MTLTexture> paper = nil;
    };

    id<MTLDevice> device_;
    Paper paper_;
    std::shared_ptr<Progress> progress_;
    /// One text after the other, so that the last one for a picture stays.
    dispatch_queue_t queue_;
};

}  // namespace vw::client
