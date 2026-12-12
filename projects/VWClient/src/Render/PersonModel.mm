#include <VWClient/Render/PersonModel.hpp>

#include <VWClient/Render/Upload.hpp>

#include <algorithm>

namespace vw::client {
namespace {

static_assert(sizeof(PersonFile::Point) == sizeof(VWPersonPoint) &&
              sizeof(PersonFile::Move) == sizeof(VWPersonMove));
static_assert(PersonFile::kMaxPieces + 1 == VWPeoplePieces);

simd_float3 simd_of(const avatar::Vector3& v) {
    return {v.x, v.y, v.z};
}

}  // namespace

PersonModel::PersonModel(id<MTLDevice> device, const PersonFile& file, FindTexture find)
    : shape_(file.shape()),
      levels_(file.levels()),
      low_(simd_of(file.low())),
      size_(simd_of(file.size())),
      move_size_(file.move_size()),
      points_(upload(device, file.points())),
      starts_(upload(device, file.starts())),
      // A buffer cannot be empty.
      moves_(upload(device, file.moves().empty() ? std::vector<PersonFile::Move>(1) : file.moves())),
      indices_(upload(device, file.indices())),
      pieces_(file.pieces()) {
    for (const auto& surface : file.surfaces()) {
        surfaces_.push_back({.kind = surface.kind,
                             .color = texture(surface.color, find),
                             .slope = texture(surface.slope, find),
                             .roughness = surface.roughness,
                             .piece = surface.piece});
    }
}

unsigned int PersonModel::texture(const std::string& name, FindTexture find) {
    if (name.empty()) {
        return VWPeopleNoTexture;
    }
    id<MTLTexture> found = find(@(name.c_str()));
    // Pieces of clothing may share one.
    const auto known = std::ranges::find(textures_, found);
    if (found != nil && known != textures_.end()) {
        return static_cast<unsigned int>(known - textures_.begin());
    }
    if (found == nil || textures_.size() == VWPeopleTextures) {
        is_whole_ = false;
        return VWPeopleNoTexture;
    }
    textures_.push_back(found);
    return static_cast<unsigned int>(textures_.size() - 1);
}

float PersonModel::scale() const {
    return avatar::Skeleton::kEyeHeightMetres / shape_.eye_height();
}

void PersonModel::dye(const Outfit& outfit, std::span<simd_float3, VWPeoplePieces> dyes) const {
    dyes[0] = simd_float3{1, 1, 1};
    for (std::size_t i = 0; i < pieces_.size(); ++i) {
        dyes[i + 1] = simd_of(pieces_[i].dyes[outfit.pick(i, pieces_[i].dye_count)]);
    }
}

void PersonModel::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setVertexBuffer:points_ offset:0 atIndex:VWPeopleBufferPoints];
    [encoder setVertexBuffer:starts_ offset:0 atIndex:VWPeopleBufferStarts];
    [encoder setVertexBuffer:moves_ offset:0 atIndex:VWPeopleBufferMoves];
    [encoder setVertexBytes:surfaces_.data()
                     length:surfaces_.size() * sizeof(VWPersonSurface)
                    atIndex:VWPeopleBufferSurfaces];
    [encoder setFragmentBytes:surfaces_.data()
                       length:surfaces_.size() * sizeof(VWPersonSurface)
                      atIndex:VWPeopleBufferSurfaces];
    if (!textures_.empty()) {
        [encoder setFragmentTextures:textures_.data()
                           withRange:NSMakeRange(VWTextureIndexPeople, textures_.size())];
    }
}

void PersonModel::bind_level(id<MTLRenderCommandEncoder> encoder, std::size_t level, bool with_face) const {
    const auto& part = levels_[level];
    const VWPersonBody body{.low = low_,
                            .size = size_,
                            .move_size = move_size_,
                            .first_point = part.points.first,
                            .first_start = part.first_start,
                            .moved_count = with_face ? part.moved_count : 0};
    [encoder setVertexBytes:&body length:sizeof(body) atIndex:VWPeopleBufferBody];
}

void PersonModel::draw(id<MTLRenderCommandEncoder> encoder, std::size_t level, Part part,
                       NSUInteger first_person, NSUInteger person_count) const {
    const auto& of_level = levels_[level];
    const auto& range = part == Part::Solid ? of_level.solid : part == Part::Cut ? of_level.cut : of_level.soft;
    if (range.count == 0 || person_count == 0) {
        return;
    }
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:range.count
                         indexType:MTLIndexTypeUInt16
                       indexBuffer:indices_
                 indexBufferOffset:range.first * sizeof(std::uint16_t)
                     instanceCount:person_count
                        baseVertex:static_cast<NSInteger>(of_level.points.first)
                      baseInstance:first_person];
}

}  // namespace vw::client
