#include <VWClient/Render/SceneUniformRing.hpp>

#include <cstring>

namespace vw::client {

SceneUniformRing::SceneUniformRing(id<MTLDevice> device)
    : buffer_([device newBufferWithLength:kStride * kFramesInFlight
                                  options:MTLResourceStorageModeShared]),
      free_slots_(dispatch_semaphore_create(kFramesInFlight)) {}

void SceneUniformRing::begin_frame(id<MTLCommandBuffer> commands) {
    dispatch_semaphore_wait(free_slots_, DISPATCH_TIME_FOREVER);
    slot_ = (slot_ + 1) % kFramesInFlight;

    dispatch_semaphore_t free_slots = free_slots_;
    [commands addCompletedHandler:^(id<MTLCommandBuffer>) {
      dispatch_semaphore_signal(free_slots);
    }];
}

void SceneUniformRing::write(const VWSceneUniforms& uniforms) {
    std::memcpy(static_cast<std::byte*>(buffer_.contents) + offset(), &uniforms, sizeof(uniforms));
}

void SceneUniformRing::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setVertexBuffer:buffer_ offset:offset() atIndex:VWBufferIndexScene];
    [encoder setFragmentBuffer:buffer_ offset:offset() atIndex:VWBufferIndexScene];
}

}  // namespace vw::client
