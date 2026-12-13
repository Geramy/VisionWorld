#include <VWClient/Render/FrameMemory.hpp>

namespace vw::client {

FrameMemory::FrameMemory(id<MTLDevice> device)
    : device_(device), free_slots_(dispatch_semaphore_create(kFramesInFlight)) {}

void FrameMemory::begin_frame(id<MTLCommandBuffer> commands) {
    dispatch_semaphore_wait(free_slots_, DISPATCH_TIME_FOREVER);
    slot_ = (slot_ + 1) % kFramesInFlight;
    rooms_[slot_].parts.free_all();

    dispatch_semaphore_t free_slots = free_slots_;
    [commands addCompletedHandler:^(id<MTLCommandBuffer>) {
      dispatch_semaphore_signal(free_slots);
    }];
}

FrameMemory::Place FrameMemory::take_bytes(std::size_t bytes) {
    // Also nothing must lie inside the buffer, not at its end.
    bytes = std::max<std::size_t>(bytes, 1);
    auto& room = rooms_[slot_];
    if (const auto first = room.parts.take(bytes)) {
        return {room.buffer, *first};
    }
    // What this frame has taken before stays in the old buffer.
    const auto wanted = std::max({kFewestBytes, 2 * room.parts.bytes(), bytes});
    room = {[device_ newBufferWithLength:wanted options:MTLResourceStorageModeShared], MemoryParts{wanted}};
    room.buffer.label = @"What each frame writes";
    return {room.buffer, room.parts.take(bytes).value_or(0)};
}

}  // namespace vw::client
