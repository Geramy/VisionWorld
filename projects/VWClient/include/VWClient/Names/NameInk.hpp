#pragma once

#import <Metal/Metal.h>

#include <cstddef>
#include <string>

namespace vw::client {

/// Writes names into pictures that the graphics chip can read.
class NameInk {
public:
    static constexpr std::size_t kWidth = 768;
    static constexpr std::size_t kHeight = 96;

    /// One picture for each of `count` names, in smaller sizes too.
    NameInk(id<MTLDevice> device, std::size_t count);

    /// Returns how much of the width the name takes, from 0 to 1. One that is too
    /// long ends in dots. The chip must not be reading `picture`.
    float write(const std::string& name, std::size_t picture);

    [[nodiscard]] id<MTLTexture> pictures() const { return pictures_; }

private:
    id<MTLTexture> pictures_;
};

}  // namespace vw::client
