#include <VWClient/Render/PersonModel.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Body/PictureLengths.hpp>

#include <algorithm>
#include <atomic>

namespace vw::client {
namespace {

static_assert(sizeof(PersonFile::Move) == sizeof(VWPersonMove));
static_assert(PersonColors::kParts == VWPeopleParts && PersonColors::kEyes == VWPeopleEyes);

/// The most that can be handed over without a buffer of its own.
constexpr std::size_t kMostBytes = 4096;
static_assert((PersonFile::kMaxSurfaces + JoinedBody::kMaxThings * ThingMesh::kMaxSurfaces) *
                  sizeof(VWPersonSurface) <= kMostBytes);

simd_float3 simd_of(const avatar::Vector3& v) {
    return {v.x, v.y, v.z};
}

}  // namespace

PersonModel::PersonModel(id<MTLDevice> device, const PersonFile& file, PictureLibrary& library)
    : body_(device, file.shape(), file.low(), file.size(), file.move_size(), file.points()),
      levels_(file.levels()),
      starts_(upload(device, file.starts(), @"People: starts of moves")),
      // A buffer cannot be empty.
      moves_(upload(device, file.moves().empty() ? std::vector<PersonFile::Move>(1) : file.moves(),
                    @"People: moves")),
      indices_(upload(device, file.indices(), @"People: triangles")) {
    const auto parts = PersonColors::parts_of(file);
    const PictureLengths lengths{file};
    for (const auto& surface : file.surfaces()) {
        const auto metres = lengths.of(surfaces_.size());
        surfaces_.push_back({.kind = surface.kind,
                             .color = picture(surface.color, library),
                             .slope = picture(surface.slope, library),
                             .roughness = surface.roughness,
                             .part = static_cast<unsigned int>(parts[surfaces_.size()]),
                             .metres = {metres.along_u, metres.along_v}});
    }
}

std::uint64_t PersonModel::next_number() {
    static std::atomic<std::uint64_t> last{0};
    return ++last;
}

VWPersonPicture PersonModel::picture(const std::string& name, PictureLibrary& library) {
    if (name.empty()) {
        return {VWPeopleNoPicture, 0};
    }
    const auto found = library.add(name);
    is_whole_ = is_whole_ && found.shelf != VWPeopleNoPicture;
    return found;
}

const PersonBody& PersonModel::body_or(const PersonBody* own) const {
    // Somebody may have changed their look a moment before their body.
    return own != nullptr && own->point_count() == body_.point_count() ? *own : body_;
}

float PersonModel::scale() const {
    return avatar::Skeleton::kEyeHeightMetres / body_.shape().eye_height();
}

void PersonModel::learn_colors(const PersonFile& file, const PointColors& points) {
    colors_ = PersonColors{file, points.of(body_.points(), file.levels().front().points.count, surfaces_)};
    for (auto& surface : surfaces_) {
        surface.usual = simd_of(colors_.average(surface.part).value_or(avatar::Vector3{1, 1, 1}));
    }
    drawn_surfaces_ = upload(starts_.device, surfaces_, @"People: surfaces");
}

void PersonModel::dye(VWPerson& person, const Outfit& outfit) const {
    std::ranges::fill(person.dyes, simd_float4{1, 1, 1, 0});
    const auto& pieces = colors_.pieces();
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        person.dyes[i + 1] = simd_make_float4(simd_of(pieces[i].dyes[outfit.pick(i, pieces[i].dye_count)]), 0);
    }
}

void PersonModel::dye(VWPerson& person, const avatar::AvatarLook& look, const PersonSkin* skin,
                      std::size_t level) const {
    std::ranges::transform(colors_.dyes_for(look), person.dyes, [](const PersonColors::Dye& dye) {
        return simd_make_float4(simd_of(dye.color), dye.replaces ? 1.0F : 0.0F);
    });
    person.growth = simd_of(colors_.growth_for(look));
    if (skin != nullptr) {
        person.dyes[PersonColors::kSkin] = skin->dye_at(level);
    }
}

void PersonModel::bind(id<MTLRenderCommandEncoder> encoder, const PersonSkin* skin) const {
    id<MTLBuffer> surfaces = skin == nullptr ? drawn_surfaces_ : skin->surfaces();
    [encoder setVertexBuffer:starts_ offset:0 atIndex:VWPeopleBufferStarts];
    [encoder setVertexBuffer:moves_ offset:0 atIndex:VWPeopleBufferMoves];
    [encoder setVertexBuffer:surfaces offset:0 atIndex:VWPeopleBufferSurfaces];
    [encoder setFragmentBuffer:surfaces offset:0 atIndex:VWPeopleBufferSurfaces];
}

void PersonModel::bind_level(id<MTLRenderCommandEncoder> encoder, const PersonBody& body, std::size_t level,
                             bool with_shapes, const PersonSkin* skin) const {
    body.bind(encoder);
    if (body.worn() != nullptr) {
        bind_surfaces(encoder, *body.worn(), skin);
    }
    const auto& part = (body.worn() == nullptr ? levels_ : body.worn()->levels)[level];
    const VWPersonBody places{.low = body.low(),
                              .size = body.size(),
                              .move_size = body.move_size(),
                              .first_point = part.points.first,
                              .first_start = part.first_start,
                              .moved_count = with_shapes ? part.moved_count : 0};
    [encoder setVertexBytes:&places length:sizeof(places) atIndex:VWPeopleBufferBody];
}

void PersonModel::bind_surfaces(id<MTLRenderCommandEncoder> encoder, const WornThings& worn,
                                const PersonSkin* skin) const {
    auto all = surfaces_;
    if (skin != nullptr) {
        const auto* painted = static_cast<const VWPersonSurface*>(skin->surfaces().contents);
        std::copy_n(painted, all.size(), all.begin());
    }
    all.insert(all.end(), worn.surfaces.begin(), worn.surfaces.end());
    [encoder setVertexBytes:all.data() length:all.size() * sizeof(all[0]) atIndex:VWPeopleBufferSurfaces];
    [encoder setFragmentBytes:all.data() length:all.size() * sizeof(all[0]) atIndex:VWPeopleBufferSurfaces];
}

void PersonModel::draw(id<MTLRenderCommandEncoder> encoder, const PersonBody& body, std::size_t level, Part part,
                       NSUInteger first_person, NSUInteger person_count) const {
    const auto* const worn = body.worn();
    const auto& of_level = (worn == nullptr ? levels_ : worn->levels)[level];
    const auto& range = part == Part::Solid ? of_level.solid : part == Part::Cut ? of_level.cut : of_level.soft;
    if (range.count == 0 || person_count == 0) {
        return;
    }
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:range.count
                         indexType:MTLIndexTypeUInt16
                       indexBuffer:worn == nullptr ? indices_ : worn->indices
                 indexBufferOffset:range.first * sizeof(std::uint16_t)
                     instanceCount:person_count
                        baseVertex:static_cast<NSInteger>(of_level.points.first)
                      baseInstance:first_person];
}

}  // namespace vw::client
