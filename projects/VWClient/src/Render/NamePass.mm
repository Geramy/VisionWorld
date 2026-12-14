#include <VWClient/Render/NamePass.hpp>

#include <VWClientCore/Names/TagLook.hpp>

namespace vw::client {

NamePass::NamePass(const PipelineFactory& factory, id<MTLDevice> device)
    : plates_(factory, device,
              {.paper = {.width = 768, .most_lines = 1},
               .most_plates = kMaxNames,
               .pictures = kMaxNames * 2,
               .covers_others = false}) {}

void NamePass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedAvatar> people,
                      const PlateSight& sight) {
    plates_.begin_frame();
    for (const auto& person : people) {
        auto place = place_above(person, sight.eye());
        place.glow = person.voice_level;
        place.is_companion = person.avatar.is_companion != 0;
        if (person.name.empty() || place.opacity <= 0.0F) {
            continue;
        }
        if (const auto written = plates_.find(person.name, place, sight)) {
            plates_.add(*written, place, sight);
        }
    }
    plates_.encode(encoder, sight.memory);
}

PlatePass::Place NamePass::place_above(const PlacedAvatar& person, simd_float3 eye) {
    const auto look = TagLook::at(simd_distance(person.top, eye), person.avatar.scale);
    return {.bottom = person.top + simd_float3{0, look.gap_metres, 0},
            .line_metres = look.height_metres,
            .opacity = look.opacity};
}

}  // namespace vw::client
