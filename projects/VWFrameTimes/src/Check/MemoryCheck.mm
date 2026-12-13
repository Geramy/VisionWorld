#include <VWFrameTimes/Check/MemoryCheck.hpp>

#include <VWClient/Render/FrameMemory.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <set>
#include <span>
#include <vector>

namespace vw::frame_times {
namespace {

constexpr std::size_t kStep = client::MemoryParts::kStep;
constexpr std::size_t kFirstBytes = client::FrameMemory::kFewestBytes;

/// What each frame takes, one behind the other, over and over.
const std::array<std::vector<std::size_t>, 5> kFrames{{
    {1, kStep, 3 * kStep + 5},
    // Full to the last byte.
    {kFirstBytes - kStep, kStep},
    // Nothing, where no room is left.
    {kFirstBytes, 0, kStep},
    // One byte too many, after two parts that are already written.
    {kFirstBytes - 2 * kStep, 2 * kStep, 1, 7 * kStep},
    // More than there ever was, at once.
    {kStep, 5 * kFirstBytes + 3, kStep},
}};

/// Another one for each byte of each part of each frame that may be on its way.
std::uint8_t byte_of(std::size_t frame, std::size_t part, std::size_t place) {
    return static_cast<std::uint8_t>(frame * 37 + part * 11 + place + place / 251);
}

struct Seen {
    std::size_t frame;
    std::size_t part;
    std::size_t bytes;
    id<MTLBuffer> copy;
};

}  // namespace

bool MemoryCheck::run() {
    constexpr std::size_t kRounds = 30;
    client::FrameMemory memory{device_};
    std::vector<Seen> seen;
    std::set<const void*> buffers;
    std::size_t crooked = 0;
    id<MTLCommandBuffer> last = nil;
    for (std::size_t frame = 0; frame < kRounds * kFrames.size(); ++frame) {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        memory.begin_frame(commands);
        id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
        std::vector<client::FrameMemory::Place> places;
        const auto& parts = kFrames[frame % kFrames.size()];
        for (std::size_t part = 0; part < parts.size(); ++part) {
            const auto taken = memory.take<std::uint8_t>(parts[part]);
            for (std::size_t i = 0; i < taken.values.size(); ++i) {
                taken.values[i] = byte_of(frame, part, i);
            }
            places.push_back(taken.place);
            buffers.insert((__bridge const void*)taken.place.buffer);
            const bool is_inside = taken.place.offset + parts[part] <= taken.place.buffer.length &&
                                   taken.place.offset < taken.place.buffer.length;
            crooked += is_inside && taken.place.offset % kStep == 0 ? 0 : 1;
        }
        // Only now, as a later part must leave the earlier ones alone.
        for (std::size_t part = 0; part < parts.size(); ++part) {
            if (parts[part] == 0) {
                continue;
            }
            id<MTLBuffer> copy = [device_ newBufferWithLength:parts[part] options:MTLResourceStorageModeShared];
            [blit copyFromBuffer:places[part].buffer
                    sourceOffset:places[part].offset
                        toBuffer:copy
               destinationOffset:0
                            size:parts[part]];
            seen.push_back({frame, part, parts[part], copy});
        }
        [blit endEncoding];
        [commands commit];
        last = commands;
    }
    [last waitUntilCompleted];
    const auto wrong = std::ranges::count_if(seen, [](const Seen& one) {
        const std::span bytes{static_cast<const std::uint8_t*>(one.copy.contents), one.bytes};
        for (std::size_t i = 0; i < bytes.size(); ++i) {
            if (bytes[i] != byte_of(one.frame, one.part, i)) {
                return true;
            }
        }
        return false;
    });
    std::printf("%zu parts of %zu frames in %zu buffers: %td wrong, %zu at a wrong place\n", seen.size(),
                kRounds * kFrames.size(), buffers.size(), wrong, crooked);
    // Once each frame's memory has grown, it stays.
    constexpr std::size_t kMostGrowths = 3;
    const bool has_settled = buffers.size() <= client::FrameMemory::kFramesInFlight * (1 + kMostGrowths);
    return wrong == 0 && crooked == 0 && has_settled;
}

}  // namespace vw::frame_times
