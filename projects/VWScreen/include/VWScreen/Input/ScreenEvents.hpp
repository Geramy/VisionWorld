#pragma once

#include <VWClientCore/Touch/ScreenShape.hpp>
#include <VWClientCore/Touch/WalkKeys.hpp>

#include <cstdint>
#include <mutex>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {

/// What happened on a screen, a keyboard or a mouse.
struct FingerDown {
    std::int64_t finger;
    ScreenSpot spot;
    /// Like a right click: shows what can be done there, also when it ends soon.
    bool asks_for_options = false;
};
struct FingerMoved {
    std::int64_t finger;
    ScreenSpot spot;
};
struct FingerUp {
    std::int64_t finger;
};
/// Where the stick for a thumb is drawn.
struct StickPlaced {
    ScreenSpot middle;
};
/// The view turns by so many points, to the left and upwards, with no finger down.
struct ViewTurned {
    float right;
    float down;
};
struct KeyChanged {
    WalkKey key;
    bool is_down;
};
struct KeysReleased {};
struct JumpPressed {};

using ScreenEvent = std::variant<ScreenShape, StickPlaced, FingerDown, FingerMoved, FingerUp,
                                 ViewTurned, KeyChanged, KeysReleased, JumpPressed>;

/// Brings events from the main thread to the drawing thread, in order and all of them.
class ScreenEvents {
public:
    void add(const ScreenEvent& event) {
        const std::lock_guard lock{mutex_};
        waiting_.push_back(event);
    }
    [[nodiscard]] std::vector<ScreenEvent> take() {
        const std::lock_guard lock{mutex_};
        return std::exchange(waiting_, {});
    }

private:
    std::mutex mutex_;
    std::vector<ScreenEvent> waiting_;
};

}  // namespace vw::client
