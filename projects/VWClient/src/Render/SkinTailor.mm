#include <VWClient/Render/SkinTailor.hpp>

#include <VWClient/Look/SkinPicture.hpp>
#include <VWClient/Models/PageBlocks.hpp>
#include <VWClient/Render/PointColors.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>
#include <VWClientCore/Look/SkinLayout.hpp>
#include <VWClientCore/Look/Tone.hpp>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

using Part = SkinLayout::Part;

constexpr SkinTemplate::Area kWhole{0.0F, 0.0F, 1.0F, 1.0F};

std::optional<PersonFile> read(NSURL* folder, const std::string& name) {
    NSURL* file = [[folder URLByAppendingPathComponent:@(name.c_str())] URLByAppendingPathExtension:@"vwperson"];
    NSData* data = [NSData dataWithContentsOfURL:file];
    return PersonFile::read({static_cast<const std::byte*>(data.bytes), data.length});
}

/// Of a surface in the colors of a look.
VWUsualSkin skin_of(const PersonModel& model, std::size_t surface, const avatar::AvatarLook& look) {
    VWPerson person{};
    model.dye(person, look);
    const auto& own = model.surfaces()[surface];
    return {.picture = own.color,
            .usual = own.usual,
            .dye = person.dyes[own.part],
            .growth = person.growth,
            .surface = static_cast<unsigned int>(surface)};
}

/// In the colors that the person came with.
VWUsualSkin plain_of(const PersonModel& model, std::size_t surface) {
    return {.picture = model.surfaces()[surface].color,
            .usual = {1, 1, 1},
            .dye = {1, 1, 1, 0},
            .growth = {1, 1, 1},
            .surface = static_cast<unsigned int>(surface)};
}

/// A picture of a skin, in the cut that all are kept in.
struct Kept {
    Part part;
    SkinLayout::Area cut;
    id<MTLTexture> picture;
};

/// With the size of `fine` on top, if there is one.
id<MTLTexture> texture_of(id<MTLDevice> device, const ByteBuffer& page, const ByteBuffer& fine) {
    auto all = fine;
    all.insert(all.end(), page.begin(), page.end());
    return PageBlocks::texture(device, all, fine.empty() ? SkinPicture::kFineSide / 2 : SkinPicture::kFineSide, true);
}

/// The average of a picture.
simd_float3 light_of(const std::vector<scan::Pixels>& sizes) {
    const auto& point = sizes.back().points.front();
    const auto light = Tone::to_light(static_cast<std::uint32_t>(point[0] << 16U | point[1] << 8U | point[2]));
    return simd_max(simd_float3{light.x, light.y, light.z}, 1e-3F);
}

}  // namespace

std::optional<PersonFile> SkinTailor::file_of(const avatar::AvatarLook& look) const {
    const auto* set = ClothesSet::worn_in(look);
    auto dressed = set == nullptr ? std::nullopt : read(folder_, set->file_name(look.person()));
    return dressed ? std::move(dressed) : read(folder_, look.person());
}

SkinTailor::Usual SkinTailor::usual_of(const avatar::AvatarLook& look) {
    const auto file = file_of(look);
    Usual usual{.pieces = file ? SkinLayout::of(*file) : std::vector<SkinLayout::Piece>{}, .pictures = {}};
    std::erase_if(usual.pieces, [](const SkinLayout::Piece& piece) { return piece.part == Part::Far; });
    if (usual.pieces.empty()) {
        return usual;
    }
    PictureLibrary library{canvas_.device(), folder_};
    PersonModel model{canvas_.device(), *file, library};
    library.publish();
    model.learn_colors(*file, PointColors{canvas_.device(), shaders_, library});
    const SkinMesh mesh{canvas_.device(), *file};
    for (const auto& piece : usual.pieces) {
        const auto skin = skin_of(model, piece.surface, look);
        canvas_.start(PictureLibrary::side_of(skin.picture));
        canvas_.draw_usual(library, mesh, skin);
        usual.pictures.push_back(canvas_.finish());
    }
    return usual;
}

id<MTLTexture> SkinTailor::cut_of(const Usual& usual, const SkinLayout::Area& cut, id<MTLTexture> painted,
                                  NSUInteger side) {
    canvas_.start(side);
    for (std::size_t i = 0; i < usual.pieces.size(); ++i) {
        canvas_.draw(usual.pictures[i], SkinTemplate::between(usual.pieces[i].in_skin, cut, kWhole));
    }
    canvas_.draw(painted, SkinTemplate::into_cut(cut));
    return canvas_.finish();
}

std::optional<SkinPages> SkinTailor::bake(const avatar::AvatarLook& look, id<MTLTexture> painted) {
    const auto usual = usual_of(look);
    if (usual.pieces.empty()) {
        return std::nullopt;
    }
    constexpr auto kUsualSide = SkinPicture::kFineSide / 2;
    const bool is_fine = painted.width == SkinPicture::kFineSide;
    // Sets the size that is too large for most apart, as they may never need it.
    const auto pack = [&](const SkinLayout::Area& cut, ByteBuffer* fine) {
        auto sizes = canvas_.read(cut_of(usual, cut, painted, fine != nullptr ? 2 * kUsualSide : kUsualSide));
        if (fine != nullptr) {
            *fine = PageBlocks::packed({sizes.front()});
            sizes.erase(sizes.begin());
        }
        return PageBlocks::packed(sizes);
    };
    SkinPages pages;
    pages.head = pack(SkinLayout::kHead, nullptr);
    pages.face = pack(SkinLayout::kFace, is_fine ? &pages.fine_face : nullptr);
    pages.body = pack(SkinLayout::kBody, is_fine ? &pages.fine_body : nullptr);
    const bool is_packed = !pages.head.empty() && !pages.face.empty() && !pages.body.empty() &&
                           is_fine == !pages.fine_face.empty() && is_fine == !pages.fine_body.empty();
    return is_packed ? std::optional{std::move(pages)} : std::nullopt;
}

std::shared_ptr<const PersonSkin> SkinTailor::fit(const avatar::AvatarLook& look, const SkinPages& pages,
                                                  const PersonModel& model,
                                                  std::shared_ptr<PictureLibrary> library) {
    const auto file = file_of(look);
    const auto pieces = file ? SkinLayout::of(*file) : std::vector<SkinLayout::Piece>{};
    const std::array kept{Kept{Part::Head, SkinLayout::kHead, texture_of(canvas_.device(), pages.head, {})},
                          Kept{Part::Body, SkinLayout::kBody, texture_of(canvas_.device(), pages.body, pages.fine_body)},
                          Kept{Part::Face, SkinLayout::kFace, texture_of(canvas_.device(), pages.face, pages.fine_face)}};
    const bool is_possible = !pieces.empty() && file->surfaces().size() == model.surfaces().size() &&
                             std::ranges::none_of(kept, [](const Kept& one) { return one.picture == nil; });
    if (!is_possible) {
        return nullptr;
    }
    const SkinMesh mesh{canvas_.device(), *file};
    std::vector<std::string> names;
    auto surfaces = model.surfaces();
    const auto wear = [&](std::size_t surface, id<MTLTexture> picture) {
        names.push_back("painted-" + std::to_string(++made_));
        surfaces[surface].color = library->add(names.back(), picture);
        return surfaces[surface].color.shelf != VWPeopleNoPicture;
    };
    const auto packed = [&] {
        const auto sizes = canvas_.read(canvas_.finish());
        return PageBlocks::texture(canvas_.device(), PageBlocks::packed(sizes), sizes.front().width, true);
    };
    bool is_whole = true;
    for (auto piece = pieces.begin(); piece != pieces.end();) {
        const auto surface = piece->surface;
        const auto own = std::ranges::find(kept, piece->part, &Kept::part);
        if (own != kept.end() && own->cut == piece->in_skin) {
            const bool is_fine = library->fits(own->picture);
            const auto& page = own->part == Part::Face ? pages.face : pages.body;
            is_whole = wear(surface, is_fine ? own->picture : texture_of(canvas_.device(), page, {})) && is_whole;
            ++piece;
            continue;
        }
        const auto usual = plain_of(model, surface);
        canvas_.start(PictureLibrary::side_of(usual.picture));
        canvas_.draw_usual(*library, mesh, usual);
        for (; piece != pieces.end() && piece->surface == surface; ++piece) {
            for (const auto& one : kept) {
                canvas_.draw(one.picture, SkinTemplate::between(one.cut, piece->in_skin, piece->in_picture));
            }
        }
        is_whole = wear(surface, packed()) && is_whole;
    }
    library->publish();
    auto made = std::make_shared<const PersonSkin>(
        model, PersonSkin::Pictures{.library = library,
                                    .names = std::move(names),
                                    .surfaces = upload(canvas_.device(), surfaces),
                                    .brighter = brighter(pieces, kept[1].picture, model, *library, mesh),
                                    .bare_level = model.level_count() - 1});
    return is_whole ? made : nullptr;
}

simd_float3 SkinTailor::brighter(const std::vector<SkinLayout::Piece>& pieces, id<MTLTexture> body,
                                 const PersonModel& model, const PictureLibrary& library, const SkinMesh& mesh) {
    const auto surface = std::ranges::find(pieces, Part::Body, &SkinLayout::Piece::part)->surface;
    const auto usual = plain_of(model, surface);
    const auto side = PictureLibrary::side_of(usual.picture);
    canvas_.start(side);
    canvas_.draw_usual(library, mesh, usual);
    const auto before = light_of(canvas_.read(canvas_.finish()));
    canvas_.start(side);
    canvas_.draw(body, SkinTemplate::between(kWhole, kWhole, kWhole));
    return light_of(canvas_.read(canvas_.finish())) / before;
}

std::optional<scan::Pixels> SkinTailor::template_of(const avatar::AvatarLook& look, id<MTLTexture> left_out) {
    const auto usual = usual_of(look);
    if (usual.pieces.empty()) {
        return std::nullopt;
    }
    canvas_.start(SkinPicture::kFineSide);
    // Each is finer than what the ones before show of it.
    for (std::size_t i = 0; i < usual.pieces.size(); ++i) {
        canvas_.draw(usual.pictures[i], SkinTemplate::from_cut(usual.pieces[i].in_skin));
    }
    canvas_.take_away(left_out);
    return std::move(canvas_.read(canvas_.finish()).front());
}

}  // namespace vw::client
