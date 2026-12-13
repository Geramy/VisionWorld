#pragma once

#include <VWClientCore/Map/LargeMap.hpp>
#include <VWClientCore/Options/OptionBoard.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <functional>
#include <optional>
#include <span>

namespace vw::client {

/// What a finger can touch in the view, as last drawn.
struct ScreenThings {
    std::optional<RoundTarget> small_map;
    std::span<const std::optional<RoundTarget>> buttons;
    const LargeMap& large_map;
    const OptionBoard* options;
    /// Whether a look meets the file that the player may import.
    std::function<bool(const Ray&)> is_on_preview;

    /// Whether one of them is there, or something covers the whole view.
    [[nodiscard]] bool is_at(const Ray& ray) const;
};

}  // namespace vw::client
