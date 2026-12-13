#pragma once

#include <cstdint>

namespace vw::things {

/// How large one imported file may be, for makers, devices and the server alike. How much
/// somebody imports has no limit here.
struct ImportLimits {
    /// Of the file that a device opens, and what it opens to show it to its owner only.
    static constexpr std::uint32_t kOpenedBytes = 256U << 20U;
    static constexpr std::uint32_t kOpenedTriangles = 2'000'000;
    static constexpr std::uint32_t kOpenedPictureSide = 8192;

    /// Of a picture of a painted skin.
    static constexpr std::uint32_t kSkinPictureBytes = 64U << 20U;

    /// Of what the world takes: the finest shape of the model.
    static constexpr std::uint32_t kTriangles = 300'000;
    /// What a square of land carries together, so nothing finer can be placed for now.
    static constexpr std::uint32_t kPlacedTriangles = 50'000;
    static constexpr std::uint32_t kMaterials = 256;
    static constexpr std::int32_t kShortestMillimetres = 10;
    static constexpr std::int32_t kLongestMillimetres = 100'000;

    /// All shapes of the model, packed.
    static constexpr std::uint32_t kShapeBytes = 12U << 20U;
    /// On which the pictures lie side by side, as many as one model may have.
    static constexpr std::uint32_t kPages = 32;
    static constexpr std::uint32_t kPageBytes = 1U << 20U;
};

}  // namespace vw::things
