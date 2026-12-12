#include <VWClient/Render/NamePass.hpp>

#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClientCore/Names/TagLook.hpp>

#include <algorithm>
#include <cstring>

namespace vw::client {
namespace {

constexpr std::size_t kBytesPerFrame = sizeof(VWNameTag) * NamePass::kMaxNames;

/// For a life-size figure, which is 1.77 m tall.
constexpr float kLowerEdgeMetres = 1.86F;

/// Writing takes a moment, so a crowd gets its names over several frames.
constexpr std::size_t kMaxWrittenPerFrame = 2;

constexpr auto kShape = static_cast<float>(NameInk::kWidth) / static_cast<float>(NameInk::kHeight);

/// Names this far outside the view are ready before the head gets there.
constexpr float kMarginPerMetre = 0.1F;

}  // namespace

NamePass::NamePass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"name_vertex", @"name_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      buffer_([device newBufferWithLength:kBytesPerFrame * SceneUniformRing::kFramesInFlight
                                  options:MTLResourceStorageModeShared]),
      ink_(device, kPictures),
      shelf_(kPictures, SceneUniformRing::kFramesInFlight) {}

void NamePass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedAvatar> people,
                      const simd_float4x4& world_from_head, const ViewBounds& bounds, std::size_t slot) {
    shelf_.begin_frame();
    tags_.clear();
    written_ = 0;
    for (const auto& person : people) {
        if (tags_.size() == kMaxNames) {
            break;
        }
        add_tag(person, world_from_head, bounds);
    }
    if (tags_.empty()) {
        return;
    }
    // Furthest first, so near names cover far ones.
    std::ranges::reverse(tags_);
    const auto offset = slot * kBytesPerFrame;
    std::memcpy(static_cast<std::byte*>(buffer_.contents) + offset, tags_.data(),
                tags_.size() * sizeof(VWNameTag));

    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBuffer:buffer_ offset:offset atIndex:VWBufferIndexNames];
    [encoder setFragmentTexture:ink_.pictures() atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:tags_.size()];
}

void NamePass::add_tag(const PlacedAvatar& person, const simd_float4x4& world_from_head,
                       const ViewBounds& bounds) {
    if (person.name.empty()) {
        return;
    }
    const auto eye = world_from_head.columns[3].xyz;
    const auto& avatar = person.avatar;
    const auto bottom = avatar.position + simd_float3{0, kLowerEdgeMetres * avatar.scale, 0};
    const auto metres = simd_distance(bottom, eye);
    const auto look = TagLook::at(metres, avatar.scale);
    if (look.opacity <= 0.0F) {
        return;
    }
    const auto half_height = look.height_metres / 2;
    const auto centre = bottom + simd_float3{0, half_height, 0};
    const auto reach = half_height * kShape + metres * kMarginPerMetre;
    if (!bounds.may_see(centre - reach, centre + reach)) {
        // Keeps its picture, or every turn of the head would have it written again.
        static_cast<void>(shelf_.find(person.name));
        return;
    }
    const auto picture = picture_of(person.name);
    if (!picture) {
        return;
    }

    const auto to_eye = simd_normalize(eye - centre);
    // Upright, except for someone straight above or below.
    const auto across = simd_cross(simd_float3{0, 1, 0}, to_eye);
    const auto right =
        simd_length(across) > 0.05F ? simd_normalize(across) : world_from_head.columns[0].xyz;
    const auto used = used_widths_[*picture];
    tags_.push_back({.centre = centre,
                     .right = right * half_height * kShape * used,
                     .up = simd_normalize(simd_cross(to_eye, right)) * half_height,
                     .opacity = look.opacity,
                     .picture = static_cast<unsigned int>(*picture),
                     .used_width = used});
}

std::optional<std::size_t> NamePass::picture_of(const std::string& name) {
    if (const auto known = shelf_.find(name)) {
        return known;
    }
    if (written_ == kMaxWrittenPerFrame) {
        return std::nullopt;
    }
    const auto picture = shelf_.put(name);
    if (picture) {
        ++written_;
        used_widths_[*picture] = ink_.write(name, *picture);
    }
    return picture;
}

}  // namespace vw::client
