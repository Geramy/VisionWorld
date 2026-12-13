#pragma once

#include <VWFrameTimes/Shaders/PipelineBook.hpp>
#include <VWFrameTimes/Shaders/RecordedStep.hpp>

#import <Metal/Metal.h>

#include <cstdint>
#include <functional>
#include <vector>

namespace vw::frame_times {

/// Tells a recorded picture to the graphics chip again, as it was or with single pipelines changed.
class Replay {
public:
    enum class Look : std::uint8_t {
        LeftOut,
        Usual,
        /// One even color in the place of its pixel shader.
        Painted,
        /// Each pixel that it covers is worked out, whatever lies before it.
        EveryPixel,
        /// The same with one even color.
        EveryPixelEven,
        /// Its corners are worked out, and no pixel.
        OnlyCorners,
        /// As usual, and counts the pixels that pass the test of depth.
        Counted,
    };
    /// What to do with a pipeline.
    using Choice = std::function<Look(const PipelineBook::Entry&)>;

    Replay(id<MTLDevice> device, const PipelineBook& book, std::vector<RecordedStep> steps);

    /// The whole picture. The next picture waits for it, so that their times add up.
    void encode(id<MTLCommandBuffer> commands, const Choice& choice) const;
    /// Only `entry`, `times` over in each step that has it.
    void encode_only(id<MTLCommandBuffer> commands, const PipelineBook::Entry& entry, Look look, int times) const;
    /// Both eyes' pixels of `entry` that nothing hides, after encode() has drawn the whole picture into the same memory.
    void encode_seen(id<MTLCommandBuffer> commands, const PipelineBook::Entry& entry, id<MTLBuffer> count) const;
    /// All pixels that `entry` covers, hidden or not.
    void encode_covered(id<MTLCommandBuffer> commands, const PipelineBook::Entry& entry, id<MTLBuffer> count) const;

    /// All that has a draw or dispatch, and how many corners or points and how many draws that are.
    struct Work {
        const PipelineBook::Entry* entry;
        std::size_t points = 0;
        std::size_t draws = 0;
    };
    [[nodiscard]] std::vector<Work> works() const;

private:
    struct Order {
        Choice choice;
        int times = 1;
        bool is_seen_only = false;
        id<MTLBuffer> count = nil;
    };
    void encode(id<MTLCommandBuffer> commands, const Order& order) const;
    void render(id<MTLCommandBuffer> commands, const RecordedStep& step, const Order& order) const;
    void compute(id<MTLCommandBuffer> commands, const RecordedStep& step, const Order& order) const;

    const PipelineBook& book_;
    std::vector<RecordedStep> steps_;
    id<MTLDepthStencilState> always_;
    id<MTLDepthStencilState> in_front_;
    id<MTLFence> fence_;
};

}  // namespace vw::frame_times
