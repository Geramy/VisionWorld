#pragma once

#include <VWClient/Render/ShaderTypes.h>

#import <Metal/Metal.h>

#include <cstddef>

namespace vw::client {

/// Uniform memory for several frames, so the CPU never writes what the GPU is
/// still reading.
class SceneUniformRing {
public:
    static constexpr std::size_t kFramesInFlight = 3;

    explicit SceneUniformRing(id<MTLDevice> device);

    /// Waits until a slot is free, then moves to it. The slot is freed when
    /// `commands` finish.
    void begin_frame(id<MTLCommandBuffer> commands);

    void write(const VWSceneUniforms& uniforms);
    void bind(id<MTLRenderCommandEncoder> encoder) const;

    /// Which of kFramesInFlight this frame may write, for others with such memory.
    [[nodiscard]] std::size_t slot() const { return slot_; }

private:
    [[nodiscard]] std::size_t offset() const { return slot_ * kStride; }

    /// Metal wants constant data on a 256-byte boundary.
    static constexpr std::size_t kStride = (sizeof(VWSceneUniforms) + 255) / 256 * 256;

    id<MTLBuffer> buffer_;
    dispatch_semaphore_t free_slots_;
    std::size_t slot_ = 0;
};

}  // namespace vw::client
