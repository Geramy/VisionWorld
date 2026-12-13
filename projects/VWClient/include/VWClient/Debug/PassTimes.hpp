#pragma once

#include <VWClientCore/Timing/StageTally.hpp>

#import <Metal/Metal.h>

#include <array>
#include <atomic>
#include <functional>
#include <memory>

namespace vw::client {

/// Where a pass writes down when the corners and the pixels began and ended.
struct PassStamps {
    /// Nil when nobody wants to know.
    id<MTLCounterSampleBuffer> buffer = nil;
    NSUInteger first = 0;

    static constexpr NSUInteger kCount = 4;

    void attach(MTLRenderPassDescriptor* pass) const;
};

/// Measures how long the graphics chip works on the corners and on the pixels of each pass. Says which
/// of them limits a picture, which its whole time does not. Not every device can do it.
class PassTimes {
public:
    enum class Pass : NSUInteger { World, GazeAreas };

    explicit PassTimes(id<MTLDevice> device);

    /// The next stamps belong to a new picture.
    void begin_frame();
    [[nodiscard]] PassStamps stamps(Pass pass);
    /// Call before `commands` start, or not at all. `tell` gets the times on a thread of the graphics chip.
    void watch(id<MTLCommandBuffer> commands, std::function<void(const ChipTimes&)> tell);

private:
    static constexpr std::size_t kPasses = 2;

    /// One for each picture on its way, and one more for a late report.
    struct Slot {
        id<MTLCounterSampleBuffer> buffer;
        /// Somebody still waits for what is in it.
        std::atomic_bool is_read = false;
    };
    /// The chip counts in its own unit.
    struct Clock {
        MTLTimestamp ticks = 0;
        double seconds = 0.0;

        [[nodiscard]] static Clock now(id<MTLDevice> device);
    };

    id<MTLDevice> device_;
    std::shared_ptr<std::array<Slot, 4>> slots_ = std::make_shared<std::array<Slot, 4>>();
    Clock began_;
    std::size_t next_ = 0;
    /// None when the picture is not measured.
    Slot* slot_ = nullptr;
    std::array<bool, kPasses> is_stamped_{};
};

}  // namespace vw::client
