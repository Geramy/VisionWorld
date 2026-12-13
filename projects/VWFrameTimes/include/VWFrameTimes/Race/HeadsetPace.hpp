#pragma once

#include <VWClient/Performance/RoutePicture.hpp>

#include <string>
#include <vector>

namespace vw::frame_times {

/// Draws whole pictures at the pace of a headset. Pictures without a gap also wait for each other, which a headset
/// never sees. With a gap, the large chip of a Mac falls to one of several low speeds, where memory seems cheap.
/// So other work fills most of each gap, and the chip is as busy as in a headset.
class HeadsetPace {
public:
    HeadsetPace(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// A line for each of `views`, for tools/performance/race.py: the milliseconds in the middle of `pictures`
    /// for the picture, its corners, its pixels and a fixed piece of work, and how often that fits into the picture.
    [[nodiscard]] std::string run(const std::vector<std::string>& views, int pictures);

private:
    [[nodiscard]] std::string measure(const client::RouteStop& stop, int pictures);
    /// So many times, after the picture. Gives what to wait for.
    id<MTLCommandBuffer> do_fixed_work(NSUInteger times);

    id<MTLDevice> device_;
    id<MTLCommandQueue> queue_;
    client::RoutePicture picture_;
    id<MTLComputePipelineState> fixed_work_;
    id<MTLBuffer> fixed_result_;
    /// The fixed work waits until the picture is finished, or both would share the chip.
    id<MTLEvent> finished_;
    std::uint64_t drawn_ = 0;
    /// So many fixed works keep the chip busy.
    NSUInteger filling_ = 0;
};

}  // namespace vw::frame_times
