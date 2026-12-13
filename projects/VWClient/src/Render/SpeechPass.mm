#include <VWClient/Render/SpeechPass.hpp>

#include <VWClient/Render/NamePass.hpp>
#include <VWClientCore/Names/TagLook.hpp>

#include <chrono>
#include <utility>

namespace vw::client {

SpeechPass::SpeechPass(const PipelineFactory& factory, id<MTLDevice> device)
    : plates_(factory, device,
              {.paper = {.width = 1024, .most_lines = 3},
               .most_plates = kMaxSpeeches,
               .pictures = kMaxSpeeches * 2,
               .covers_others = true}) {}

void SpeechPass::place(std::span<const PlacedAvatar> people, SpeechBoard& board,
                       const PlateSight& sight) {
    const auto before = std::exchange(now_, std::chrono::steady_clock::now());
    seconds_ = std::chrono::duration<float>(now_ - before).count();
    plates_.begin_frame();
    if (board.is_empty()) {
        return;
    }
    for (const auto& speaker : people) {
        // Those without a name are blocked by the player.
        auto* const speech = speaker.name.empty() ? nullptr : board.above(speaker.player);
        if (speech != nullptr) {
            add(speaker, people, *speech, sight);
        }
    }
}

void SpeechPass::add(const PlacedAvatar& speaker, std::span<const PlacedAvatar> people,
                     Speech& speech, const PlateSight& sight) {
    constexpr float kGapInLines = 0.2F;
    auto place = NamePass::place_above(speaker.avatar, sight.eye());
    place.bottom.y += place.line_metres * (1.0F + kGapInLines);
    place.opacity *= speech.opacity(now_);
    const auto written = plates_.find(speech.text(), place, sight);
    if (!written) {
        return;
    }
    const auto size = plates_.size_of(*written, place.line_metres);
    speech.make_room(room_above(place.bottom, size, place.line_metres, people, sight.eye()),
                     seconds_);
    place.bottom.y += speech.lift_metres();
    place.opacity *= speech.room_opacity();
    plates_.add(*written, place, sight);
}

std::optional<float> SpeechPass::room_above(simd_float3 bottom, simd_float2 size,
                                            float line_metres,
                                            std::span<const PlacedAvatar> people,
                                            simd_float3 eye) {
    constexpr float kFaceMetresUp = 1.64F;
    /// With a little air around it, as the two eyes see it at slightly different places.
    constexpr float kFaceRadiusMetres = 0.2F;
    constexpr float kMostLines = 3.0F;

    const auto away = bottom - eye;
    const auto metres = simd_length(simd_float2{away.x, away.z});
    if (metres < 0.1F) {
        return 0.0F;
    }
    const simd_float3 ahead{away.x / metres, 0, away.z / metres};
    const simd_float3 right{-ahead.z, 0, ahead.x};
    faces_.clear();
    for (const auto& person : people) {
        const auto& avatar = person.avatar;
        const auto face = avatar.position + simd_float3{0, kFaceMetresUp * avatar.scale, 0} - eye;
        const auto depth = simd_dot(face, ahead);
        // Those in front of the plate, and the speaker, are not behind it.
        if (depth < metres + kFaceRadiusMetres * 2 || depth > TagLook::kMaxMetres) {
            continue;
        }
        const auto share = metres / depth;
        faces_.push_back({.across = simd_dot(face, right) * share,
                          .up = face.y * share - away.y,
                          .radius = kFaceRadiusMetres * avatar.scale * share});
    }
    return FaceRoom::lift(size.x, size.y, faces_, kMostLines * line_metres);
}

}  // namespace vw::client
