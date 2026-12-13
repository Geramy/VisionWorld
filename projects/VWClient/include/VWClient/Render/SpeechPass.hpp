#pragma once

#include <VWClient/Plates/PlatePass.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>
#include <VWClientCore/Speech/FaceRoom.hpp>
#include <VWClientCore/Speech/SpeechBoard.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Draws what the people nearby say above their names, and never over a face.
class SpeechPass {
public:
    /// Of more speakers at once nobody could read what they say. The nearest win.
    static constexpr std::size_t kMaxSpeeches = 8;

    SpeechPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// `people` come nearest first. Call it before names are drawn, as they fade behind this.
    void place(std::span<const PlacedAvatar> people, SpeechBoard& board, const PlateSight& sight);
    void encode(id<MTLRenderCommandEncoder> encoder, FrameMemory& memory) {
        plates_.encode(encoder, memory);
    }

private:
    void add(const PlacedAvatar& speaker, std::span<const PlacedAvatar> people, Speech& speech,
             const PlateSight& sight);
    /// How far a plate of `size` has to rise; see FaceRoom.
    [[nodiscard]] std::optional<float> room_above(simd_float3 bottom, simd_float2 size,
                                                  float line_metres,
                                                  std::span<const PlacedAvatar> people,
                                                  simd_float3 eye);

    PlatePass plates_;
    std::vector<FaceRoom::Face> faces_;
    TimePoint now_{};
    float seconds_ = 0.0F;
};

}  // namespace vw::client
