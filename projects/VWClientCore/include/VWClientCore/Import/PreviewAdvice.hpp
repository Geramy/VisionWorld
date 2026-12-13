#pragma once

#include <VWClientCore/Import/PreviewFacts.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace vw::client {

/// Something that the player should know before they import a thing.
struct PreviewAdvice {
    [[nodiscard]] bool operator==(const PreviewAdvice&) const = default;

    /// Longer than this nothing may be, nor shorter.
    static constexpr float kLongestMetres = 100.0F;
    static constexpr float kShortestMetres = 0.01F;
    /// What every headset near it can draw without effort.
    static constexpr std::size_t kMostTriangles = 100'000;

    /// A sentence for the player, in English.
    std::string words{};
    /// What a button says that helps. Empty when nothing does.
    std::string cure{};
    /// With that button, metres for each unit of the file.
    float scale = 0.0F;

    /// Metres for each unit of the file that make a thing nobody gets lost in.
    [[nodiscard]] static float first_scale(const PreviewFacts& facts);
    /// The most important first.
    [[nodiscard]] static std::vector<PreviewAdvice> on(const PreviewFacts& facts, float scale);
};

}  // namespace vw::client
