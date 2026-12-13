#pragma once

#include <VWClient/Render/SkinCanvas.hpp>
#include <VWScanCore/Pack/Pixels.hpp>

#import <Foundation/Foundation.h>

#include <cstdint>
#include <string>

namespace vw::client {

/// Pictures that people paint with any program.
struct SkinPicture {
    /// The side of the larger of the two sizes that such a picture is used in. The smaller is half of it.
    static constexpr std::uint32_t kFineSide = 2048;

    enum class PaintedOn { Template, MakeHuman };
    struct Read {
        /// Laid out as SkinTemplate, for SkinTailor::bake. Nil when there is a problem.
        id<MTLTexture> skin;
        /// What is wrong with the picture, for the player, in English. Empty when nothing is.
        std::string problem;
    };
    /// Takes a while. The app may be allowed to read the file only now.
    [[nodiscard]] static Read read(NSURL* file, PaintedOn painted_on, SkinCanvas& canvas);

    /// A .png file. Nil when the system refuses.
    [[nodiscard]] static NSData* png(const scan::Pixels& pixels);
};

}  // namespace vw::client
