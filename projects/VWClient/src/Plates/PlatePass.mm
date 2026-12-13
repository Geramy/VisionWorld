#include <VWClient/Plates/PlatePass.hpp>

#include <VWClient/Render/SceneUniformRing.hpp>

#include <algorithm>
#include <cstring>

namespace vw::client {
namespace {

/// Texts this far outside the view are ready before the head gets there.
constexpr float kMarginPerMetre = 0.1F;

wire::Vec3 vec(simd_float3 point) { return {point.x, point.y, point.z}; }

}  // namespace

PlatePass::PlatePass(const PipelineFactory& factory, id<MTLDevice> device, const Supply& supply)
    : supply_(supply),
      pipeline_(factory.make_pipeline(@"plate_vertex", @"plate_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      buffer_([device newBufferWithLength:bytes_per_frame() * SceneUniformRing::kFramesInFlight
                                  options:MTLResourceStorageModeShared]),
      ink_(device, supply.paper, supply.pictures),
      shelf_(supply.pictures, SceneUniformRing::kFramesInFlight) {}

void PlatePass::begin_frame() {
    shelf_.begin_frame();
    plates_.clear();
}

std::optional<PlatePass::Written> PlatePass::find(const std::string& text, const Place& place,
                                                  const PlateSight& sight) {
    // Asked for even out of view, or every turn of the head would have it written again.
    if (const auto known = shelf_.find(text)) {
        const auto used = ink_.used(*known);
        return used ? std::optional{Written{*known, *used}} : std::nullopt;
    }
    const auto size = size_of({.used = {1.0F, 1.0F}}, place.line_metres);
    const auto margin = simd_distance(place.bottom, sight.eye()) * kMarginPerMetre;
    const auto reach = std::max(size.x, size.y) + margin;
    if (sight.bounds.may_see(place.bottom - reach, place.bottom + reach)) {
        if (const auto picture = shelf_.put(text)) {
            ink_.start(text, *picture);
        }
    }
    return std::nullopt;
}

simd_float2 PlatePass::size_of(const Written& written, float line_metres) const {
    const auto& paper = supply_.paper;
    const auto metres_per_pixel = line_metres / static_cast<float>(Paper::kLineHeight);
    return written.used * metres_per_pixel *
           simd_float2{static_cast<float>(paper.width) / 2, static_cast<float>(paper.height())};
}

void PlatePass::add(const Written& written, const Place& place, const PlateSight& sight) {
    const auto size = size_of(written, place.line_metres);
    const auto half_height = size.y / 2;
    const auto eye = sight.eye();
    const auto centre = place.bottom + simd_float3{0, half_height, 0};
    const auto reach = std::max(size.x, half_height);
    if (is_full() || !sight.bounds.may_see(centre - reach, centre + reach)) {
        return;
    }

    const auto to_eye = simd_normalize(eye - centre);
    // Upright, except for something straight above or below.
    const auto across = simd_cross(simd_float3{0, 1, 0}, to_eye);
    const auto right =
        (simd_length(across) > 0.05F ? simd_normalize(across) : sight.world_from_head.columns[0].xyz);
    const auto up = simd_normalize(simd_cross(to_eye, right)) * half_height;
    const PlateCover::Plate plate{
        .centre = vec(centre), .right = vec(right * size.x), .up = vec(up)};
    const auto opacity = place.opacity * sight.cover.left_of(plate, vec(eye));
    if (opacity <= 0.0F) {
        return;
    }
    if (supply_.covers_others) {
        sight.cover.add(plate, opacity);
    }
    plates_.push_back({.centre = centre,
                       .right = right * size.x,
                       .up = up,
                       .opacity = opacity,
                       .corner = place.line_metres / size.y,
                       .picture = static_cast<unsigned int>(written.picture),
                       .used = written.used,
                       .glow = place.glow});
}

void PlatePass::encode(id<MTLRenderCommandEncoder> encoder, std::size_t slot) {
    if (plates_.empty()) {
        return;
    }
    // Furthest first, so near plates cover far ones.
    std::ranges::reverse(plates_);
    const auto offset = slot * bytes_per_frame();
    std::memcpy(static_cast<std::byte*>(buffer_.contents) + offset, plates_.data(),
                plates_.size() * sizeof(VWPlate));

    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBuffer:buffer_ offset:offset atIndex:VWBufferIndexPlates];
    [encoder setFragmentTexture:ink_.pictures() atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:plates_.size()];
}

}  // namespace vw::client
