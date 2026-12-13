#include <VWClient/Models/PreviewPass.hpp>

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {
namespace {

ModelPass::Placed placed(const PreviewMoment& preview, const wire::WorldPosition& origin) {
    const auto& [model, pose, mark] = preview;
    const auto place = offset_between(origin, pose.place);
    const simd_float3 foot{place.x(), place.y(), place.z()};
    const auto at = [&](const avatar::Vector3& point) {
        const auto there = pose.from_file(model.facts, point);
        return foot + simd_float3{there.x, there.y, there.z};
    };
    const auto zero = at({});
    const auto column = [&](const avatar::Vector3& axis) { return simd_make_float4(at(axis) - zero, 0.0F); };
    const auto size = pose.size(model.facts);
    return {.drawing = *model.drawing,
            .world_from_file = {{column({1, 0, 0}), column({0, 1, 0}), column({0, 0, 1}), simd_make_float4(zero, 1.0F)}},
            .middle = foot + simd_float3{0, size.y / 2, 0},
            .reach = simd_length(simd_float3{size.x, size.y, size.z}) / 2};
}

}  // namespace

PreviewPass::PreviewPass(const PipelineFactory& factory, id<MTLDevice> device)
    : models_(factory), mark_(factory, device, kMarkMetres) {}

void PreviewPass::encode(id<MTLRenderCommandEncoder> encoder, const Sight& sight) const {
    if (sight.preview != nullptr) {
        models_.encode(encoder, placed(*sight.preview, sight.origin), sight.eye, sight.bounds);
    }
}

void PreviewPass::encode_see_through(id<MTLRenderCommandEncoder> encoder, const Sight& sight) {
    if (sight.preview != nullptr) {
        models_.encode_see_through(encoder, placed(*sight.preview, sight.origin), sight.eye, sight.bounds);
        mark_.encode(encoder, sight.preview->mark);
    }
}

}  // namespace vw::client
