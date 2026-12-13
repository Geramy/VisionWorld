#pragma once

#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/View/RoundTarget.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <atomic>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vw::client {

/// What the drawing thread and the main thread tell each other while the system shows the
/// row of buttons. Only the system may let them grow while the player looks at them.
struct GrownRowLink {
    struct Button {
        /// Where the app would draw it, in the player's room.
        RoundTarget disc;
        std::string_view symbol;
        std::string_view page;
        std::uint32_t count = 0;
    };
    struct Row {
        avatar::Vector3 eye;
        /// Empty while nobody should see them.
        std::vector<Button> buttons;
    };

    std::atomic<bool> is_on{false};
    /// From the drawing thread.
    LatestValue<Row> row;
    /// In seconds of CACurrentMediaTime. The main thread moves it on as long as it shows the
    /// buttons, so that the app draws them again whatever has happened to the others.
    std::atomic<double> hangs_until{0.0};
};

}  // namespace vw::client
