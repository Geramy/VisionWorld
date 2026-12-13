#pragma once

#include <VWScanCore/Model/Model.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vw::scan {

/// What a server takes from strangers. Whoever only looks at a file of their own may allow more.
struct ModelLimits {
    std::size_t file_bytes = 32U << 20U;
    /// The description inside, without points and pictures.
    std::size_t text_bytes = 1U << 20U;
    /// All levels together.
    std::size_t triangles = 100'000;
    std::size_t levels = 4;
    std::uint32_t picture_side = 4096;
    float longest_side_metres = 100.0F;
};

enum class ModelTrouble : std::uint8_t {
    kNone,
    /// No format that can be read.
    kNotKnown,
    kDamaged,
    kFileTooLarge,
    kTooManyTriangles,
    kTooManyLevels,
    kPictureTooLarge,
    kTooWide,
    kNothingInside,
    /// Points to files or addresses outside, which are never opened.
    kNeedsOtherFiles,
    kPacked,
    kNotSupported,
};

struct ModelReading {
    /// Empty when there is trouble.
    Model model;
    ModelTrouble trouble = ModelTrouble::kNone;
};

/// For the person who brought the file.
[[nodiscard]] std::string_view words_for(ModelTrouble trouble);

}  // namespace vw::scan
