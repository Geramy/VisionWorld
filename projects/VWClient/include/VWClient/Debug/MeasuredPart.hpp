#pragma once

#include <VWClient/Render/FrameParts.hpp>

#include <array>
#include <optional>

namespace vw::client {

/// A kind of picture whose times are measured.
struct MeasuredPart {
    const char* name;
    FrameParts parts = FrameParts::all();
    /// Drawn with one even colour. The chip has the same triangles and pixels as before, so what
    /// these save adds up, unlike what is saved when parts are left out and others show instead.
    FrameParts painted = FrameParts::none();
    /// Hides the world as a journey does.
    bool is_dark = false;
    bool has_own_body = true;
    /// Every setting is read again for every picture.
    bool reads_settings = false;
    /// Without a value they come and go with the time that is left; see SpareTime.
    std::optional<bool> has_fine_details{};
};

/// In the order in which the player sees them.
inline constexpr auto kMeasuredParts = [] {
    using enum FramePart;
    constexpr auto kAll = FrameParts::all();
    constexpr auto kNone = FrameParts::none();
    return std::array{
        MeasuredPart{.name = "normal"},
        MeasuredPart{.name = "all in one colour", .painted = kAll},
        MeasuredPart{.name = "near land in one colour", .painted = kNone.with(Land)},
        MeasuredPart{.name = "far land in one colour", .painted = kNone.with(FarLand)},
        MeasuredPart{.name = "sky and water in one colour", .painted = kNone.with(Sky).with(Water)},
        MeasuredPart{.name = "people in one colour", .painted = kNone.with(People)},
        MeasuredPart{.name = "fine details always", .has_fine_details = true},
        MeasuredPart{.name = "fine details never", .has_fine_details = false},
        MeasuredPart{.name = "no people", .parts = kAll.without(People).without(Names)},
        MeasuredPart{.name = "no own body", .has_own_body = false},
        MeasuredPart{.name = "settings read", .reads_settings = true},
        MeasuredPart{.name = "nothing", .parts = kNone, .is_dark = true},
    };
}();

}  // namespace vw::client
