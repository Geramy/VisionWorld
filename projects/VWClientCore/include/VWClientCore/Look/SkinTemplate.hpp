#pragma once

#include <VWClientCore/Look/SkinLayout.hpp>

#include <span>
#include <vector>

namespace vw::client {

/// The square picture that people paint a skin on: the face upright on the upper half, and all
/// the rest below. A painted skin is kept like this. See tools/avatar/skin_template.json.
struct SkinTemplate {
    using Area = SkinLayout::Area;

    /// A rectangle that looks the same in two pictures but for its size. Where it is turned, what
    /// goes to the right in the skin goes down there, and an area may go backwards.
    struct Patch {
        Area in_skin;
        Area in_template;
        bool is_turned;
    };
    struct Step {
        Area from;
        Area to;
        bool is_turned;
    };

    /// Those that come later lie on top.
    [[nodiscard]] static std::span<const Patch> patches();

    /// What to draw from the whole skin of MakeHuman into a template.
    [[nodiscard]] static std::vector<Step> from_skin();
    /// From a template into a picture that shows this cut of the skin, and back.
    [[nodiscard]] static std::vector<Step> into_cut(const Area& cut);
    [[nodiscard]] static std::vector<Step> from_cut(const Area& cut);
    /// From a picture with one cut into a place `to` of another that shows the cut `wanted` there.
    /// Empty when they have nothing in common.
    [[nodiscard]] static std::vector<Step> between(const Area& cut, const Area& wanted, const Area& to);
};

}  // namespace vw::client
