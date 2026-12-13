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
        const auto place = place_above(person.avatar, sight.eye());
        if (person.name.empty() || place.opacity <= 0.0F) {
            continue;
        }
        if (const auto written = plates_.find(person.name, place, sight)) {
            plates_.add(*written, place, sight);
        }
    }
    plates_.encode(encoder, sight.slot);
}

PlatePass::Place NamePass::place_above(const VWAvatar& avatar, simd_float3 eye) {
    /// For a life-size figure, which is 1.77 m tall.
    constexpr float kLowerEdgeMetres = 1.86F;
    const auto bottom = avatar.position + simd_float3{0, kLowerEdgeMetres * avatar.scale, 0};
    const auto look = TagLook::at(simd_distance(bottom, eye), avatar.scale);
    return {.bottom = bottom, .line_metres = look.height_metres, .opacity = look.opacity};
}

}  // namespace vw::client
