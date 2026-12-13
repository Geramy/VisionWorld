#pragma once

#include <VWClientCore/Import/PreviewGrip.hpp>
#include <VWClientCore/Import/PreviewModel.hpp>
#include <VWClientCore/Things/BuildWish.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>

#include <cstdint>
#include <optional>
#include <variant>

namespace vw::client {

/// Between the pages of the app and the drawing thread, about a file that may be imported.
/// Nothing of it ever leaves the device.
struct PreviewLink {
    struct TurnBy {
        float radians;
    };
    struct ScaleTo {
        /// Metres for each unit of the file.
        float scale;
    };
    struct StandUp {};
    struct ComeHere {};
    struct DragFor {
        PreviewDrag way;
    };
    using Step = std::variant<TurnBy, ScaleTo, StandUp, ComeHere, DragFor>;

    /// What the drawing thread knows about it.
    struct Report {
        /// That of the model; 0 for none.
        std::uint32_t number = 0;
        float scale = 1.0F;
        bool is_tipped = false;
        /// Where it stands. Empty before it was shown.
        std::optional<BuildWish::Spot> spot{};
    };

    /// To the drawing thread. An empty one takes it away.
    LatestValue<std::optional<PreviewModel>> models;
    Mailbox<Step> steps;
    /// To the pages.
    LatestValue<Report> reports;
};

}  // namespace vw::client
