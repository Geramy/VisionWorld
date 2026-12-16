#include <VWClient/Models/PackedModel.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWFiles/Shelf/FileName.hpp>

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace vw::client {
namespace {

static_assert(sizeof(VWPackedPoint) == sizeof(wire::ModelPoint) && alignof(VWPackedPoint) == 4);
static_assert(static_cast<int>(scan::ModelPack::Solidity::kCut) == VWCut &&
              static_cast<int>(scan::ModelPack::Solidity::kSeeThrough) == VWSeeThrough);

template <typename Numbers>
simd_float3 three(const Numbers& from) {
    return {from[0], from[1], from[2]};
}

id<MTLBuffer> buffer_of(id<MTLDevice> device, const std::uint8_t* bytes, std::size_t length) {
    id<MTLBuffer> made = [device newBufferWithBytes:bytes length:length options:MTLResourceStorageModeShared];
    made.label = @"Imported models: form";
    return made;
}

VWPicturePlace place_of(const wire::ModelPlace& from, const std::vector<VWPersonPicture>& pages) {
    if (from.page() == scan::ModelPack::Place::kNone) {
        return {.shelf = VWPeopleNoPicture};
    }
    const auto page = pages[from.page()];
    return {page.shelf, page.layer, {from.corner_x(), from.corner_y()}, {from.width(), from.height()}};
}

VWPackedMaterial material_of(const wire::ModelMaterial& from, const std::vector<VWPersonPicture>& pages) {
    const auto& tint = *from.tint();
    return {.look = {.color = place_of(from.color(), pages),
                     .slope = place_of(from.slope(), pages),
                     .mixed = place_of(from.mixed(), pages),
                     .solidity = from.solidity(),
                     .is_two_sided = from.has_two_sides(),
                     .cut_below = from.cut_below(),
                     .roughness = from.roughness(),
                     .metal = from.metal(),
                     .tint = {tint[0], tint[1], tint[2], tint[3]},
                     .glow = three(*from.glow())},
            .picture_low = {(*from.picture_low())[0], (*from.picture_low())[1]},
            .picture_size = {(*from.picture_size())[0], (*from.picture_size())[1]}};
}

}  // namespace

PackedModel::PackedModel(id<MTLDevice> device, const scan::ModelFile& file, const PictureLibrary& library) {
    std::vector<VWPersonPicture> pages;
    for (const auto* page : *file.table().pages()) {
        Sha256::Digest name{};
        std::ranges::copy(*page->name(), name.begin());
        pages.push_back(library.find(files::FileName::of(name)));
    }
    std::vector<VWPackedMaterial> materials;
    for (const auto* material : *file.table().materials()) {
        materials.push_back(material_of(*material, pages));
    }
    materials_ = upload(device, materials, @"Imported models: materials");
    // Its things are drawn by their size in metres, and the file has the areas at its own.
    const auto longest = simd_reduce_max(three(*file.table().box()->size()));
    const auto in_a_metre = 1.0F / std::max(longest * longest, 1e-12F);
    in_scene_.levels = 0;
    for (const auto* from : *file.table().levels()) {
        if (in_scene_.levels == SceneModel::kMostLevels) {
            break;
        }
        in_scene_.triangle_areas[in_scene_.levels++] = from->triangle_area() * in_a_metre;
        const auto* vparts = from->vertex_parts();
        id<MTLBuffer> points_buf = nil;
        if (vparts != nullptr && vparts->size() == from->points()->size()) {
            std::vector<VWPackedPoint> tagged(from->points()->size());
            std::memcpy(tagged.data(), from->points()->Data(), tagged.size() * sizeof(VWPackedPoint));
            for (std::size_t i = 0; i < tagged.size(); ++i) {
                const auto pid = static_cast<unsigned>(vparts->Get(static_cast<flatbuffers::uoffset_t>(i)));
                tagged[i].material = static_cast<std::uint16_t>((tagged[i].material & 0x00FFU) | (pid << 8U));
            }
            points_buf = buffer_of(device, reinterpret_cast<const std::uint8_t*>(tagged.data()),
                                   tagged.size() * sizeof(VWPackedPoint));
        } else {
            points_buf = buffer_of(device, from->points()->Data(), from->points()->size() * sizeof(VWPackedPoint));
        }
        Level level{.points = points_buf,
                    .corners = buffer_of(device, from->corners()->Data(), from->corners()->size() * sizeof(std::uint32_t))};
        for (const auto* group : *from->groups()) {
            level.groups.push_back({group->first_corner(), group->corner_count(),
                                    static_cast<VWSolidity>(group->solidity()), group->has_two_sides() != 0});
        }
        levels_.push_back(std::move(level));
    }
}

std::size_t PackedModel::bytes() const {
    auto bytes = materials_.length;
    for (const auto& level : levels_) {
        bytes += level.points.length + level.corners.length;
    }
    return bytes;
}

}  // namespace vw::client
