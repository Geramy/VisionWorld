#include <VWClient/Models/ModelUpload.hpp>

#include <VWClient/Models/ModelPicture.hpp>
#include <VWClient/Render/Upload.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace vw::client {
namespace {

/// All pictures of one model together take no more than about 350 MB.
std::size_t longest_side_for(std::size_t pictures) {
    return pictures <= 16 ? 2048 : pictures <= 64 ? 1024 : 512;
}

unsigned int dye_of(const std::array<float, 3>& color) {
    unsigned int dye = 0;
    for (std::size_t i = 0; i < color.size(); ++i) {
        dye |= static_cast<unsigned int>(std::lround(std::clamp(color[i], 0.0F, 1.0F) * 255.0F)) << (8 * i);
    }
    return dye;
}

/// The graphics chip wants a picture in every place that a shader names, used or not.
id<MTLTexture> make_blank(id<MTLDevice> device) {
    constexpr std::uint32_t kWhite = 0xFFFFFFFF;
    id<MTLTexture> blank = [device
        newTextureWithDescriptor:[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                    width:1
                                                                                   height:1
                                                                                mipmapped:NO]];
    [blank replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:&kWhite bytesPerRow:sizeof kWhite];
    return blank;
}

}  // namespace

std::shared_ptr<const ModelDrawing> ModelUpload::run(id<MTLDevice> device, const scan::Model& model) {
    ModelUpload upload{device, model};
    auto drawing = std::make_shared<ModelDrawing>();
    std::ranges::transform(model.levels, std::back_inserter(drawing->levels),
                           [&](const auto& from) { return upload.level(from); });
    std::ranges::transform(model.materials, std::back_inserter(drawing->materials),
                           [&](const auto& from) { return upload.material(from); });
    upload.make_smaller_copies();
    return drawing;
}

ModelUpload::ModelUpload(id<MTLDevice> device, const scan::Model& model)
    : device_(device), model_(model), longest_side_(longest_side_for(model.pictures.size())),
      blank_(make_blank(device)) {}

ModelDrawing::Level ModelUpload::level(const scan::Model::Level& from) const {
    std::vector<VWModelPoint> points(from.points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto& place = from.points[i];
        const auto& normal = from.normals[i];
        points[i] = {.place = {place.x, place.y, place.z},
                     .normal = {normal.x, normal.y, normal.z},
                     .picture = {from.picture_places[i][0], from.picture_places[i][1]},
                     .dye = from.colors.empty() ? 0xFF'FF'FFU : dye_of(from.colors[i])};
    }
    ModelDrawing::Level made{.points = upload(device_, points), .corners = upload(device_, from.corners), .parts = {}};
    std::ranges::transform(from.parts, std::back_inserter(made.parts), [](const auto& part) {
        return ModelDrawing::Part{part.first_corner, part.corner_count, part.material};
    });
    return made;
}

ModelDrawing::Material ModelUpload::material(const scan::Model::Material& from) {
    id<MTLTexture> colors = picture(from.color_picture, true);
    id<MTLTexture> slopes = picture(from.normal_picture, false);
    ModelDrawing::Material made{.look = {},
                                .colors = colors != nil ? colors : blank_,
                                .slopes = slopes != nil ? slopes : blank_,
                                .is_see_through = from.is_see_through,
                                .has_two_sides = from.has_two_sides};
    made.look = {.color = {from.color[0], from.color[1], from.color[2], from.color[3]},
                 .glow = {from.glow[0], from.glow[1], from.glow[2]},
                 // The preview does not draw the picture that says where.
                 .metal = from.surface_picture ? 0.0F : from.metal,
                 .roughness = from.roughness,
                 .cut_below = from.cut_below,
                 .has_color_picture = colors != nil,
                 .has_slope_picture = slopes != nil};
    return made;
}

id<MTLTexture> ModelUpload::picture(std::optional<std::uint32_t> number, bool is_color) {
    if (!number) {
        return nil;
    }
    const std::pair key{*number, is_color};
    if (const auto known = pictures_.find(key); known != pictures_.end()) {
        return known->second;
    }
    @autoreleasepool {
        return pictures_.emplace(key, ModelPicture::read(device_, model_.pictures[*number], is_color, longest_side_))
            .first->second;
    }
}

void ModelUpload::make_smaller_copies() {
    id<MTLCommandBuffer> commands = [[device_ newCommandQueue] commandBuffer];
    id<MTLBlitCommandEncoder> encoder = [commands blitCommandEncoder];
    for (const auto& [key, texture] : pictures_) {
        if (texture != nil && texture.mipmapLevelCount > 1) {
            [encoder generateMipmapsForTexture:texture];
        }
    }
    [encoder endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
}

}  // namespace vw::client
