#pragma once

#include <VWClientCore/Scene/MemoryParts.hpp>

#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <type_traits>

namespace vw::client {

/// What the processor writes anew for each frame. Every frame on its way has memory of its
/// own, so nobody writes what the graphics chip is still reading, and whoever draws takes a
/// part of it. It grows with what is needed.
class FrameMemory {
public:
    static constexpr std::size_t kFramesInFlight = 3;
    /// How much each of them has to begin with, once it needs any.
    static constexpr std::size_t kFewestBytes = std::size_t{256} * 1024;

    explicit FrameMemory(id<MTLDevice> device);

    /// Waits until there is memory for one more frame. It is free again when `commands` finish.
    void begin_frame(id<MTLCommandBuffer> commands);

    /// Where a part lies. It keeps the buffer alive.
    struct Place {
        id<MTLBuffer> buffer = nil;
        NSUInteger offset = 0;

        void bind_to_vertices(id<MTLRenderCommandEncoder> encoder, NSUInteger index) const {
            [encoder setVertexBuffer:buffer offset:offset atIndex:index];
        }
        void bind_to_pixels(id<MTLRenderCommandEncoder> encoder, NSUInteger index) const {
            [encoder setFragmentBuffer:buffer offset:offset atIndex:index];
        }
        void bind(id<MTLRenderCommandEncoder> encoder, NSUInteger index) const {
            bind_to_vertices(encoder, index);
            bind_to_pixels(encoder, index);
        }
    };
    template <typename T>
    struct Part {
        std::span<T> values;
        Place place;
    };

    /// To write into before `commands` of this frame are sent.
    template <typename T>
    [[nodiscard]] Part<T> take(std::size_t count) {
        static_assert(std::is_trivially_copyable_v<T> && alignof(T) <= MemoryParts::kStep);
        const auto place = take_bytes(count * sizeof(T));
        auto* const bytes = static_cast<std::byte*>(place.buffer.contents) + place.offset;
        return {{reinterpret_cast<T*>(bytes), count}, place};
    }
    template <typename T>
    [[nodiscard]] Place write(std::span<const T> values) {
        const auto part = take<T>(values.size());
        std::ranges::copy(values, part.values.begin());
        return part.place;
    }

    /// Which of kFramesInFlight this frame is, for what the graphics chip writes itself. That
    /// has buffers of its own, as Metal keeps the order of work for whole buffers.
    [[nodiscard]] std::size_t slot() const { return slot_; }

private:
    struct Room {
        id<MTLBuffer> buffer = nil;
        MemoryParts parts;
    };

    [[nodiscard]] Place take_bytes(std::size_t bytes);

    id<MTLDevice> device_;
    std::array<Room, kFramesInFlight> rooms_;
    dispatch_semaphore_t free_slots_;
    std::size_t slot_ = 0;
};

}  // namespace vw::client
