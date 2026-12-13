#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Things/ThingSquare.hpp>

#include <cstdint>
#include <map>
#include <optional>

namespace vw::server {

/// What one player was told about things.
struct ThingView {
    struct Told {
        /// See ThingNews.
        std::uint64_t edition = 0;
        bool has_things = false;
    };

    /// Everything is told once more, as it looks different now.
    void look_again() {
        for (auto& [square, told] : squares) {
            told.edition = 0;
        }
        complete_at.reset();
    }

    std::map<things::ThingSquare, Told> squares{};
    /// Where they stood, and how new the news was, when they had been told everything.
    std::optional<wire::WorldPosition> complete_at{};
    std::uint64_t complete_edition = 0;
    /// See ThingNews::new_eyes_.
    std::uint64_t eyes = 0;
    /// Below 0 after a large packet.
    std::int64_t bytes_left = 0;
};

}  // namespace vw::server
