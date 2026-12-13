#include <VWScanCore/Pack/PackMaker.hpp>

#include "MixedPicture.hpp"
#include "PackDesk.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <iterator>
#include <map>
#include <optional>
#include <utility>

namespace vw::scan {
namespace {

using Solidity = ModelPack::Solidity;

/// The least and most solid point of the part that is used, and whether there are any between.
struct Holes {
    std::uint8_t least = 255;
    bool has_between = false;

    static Holes in(const Pixels& picture, const PackPage::Cut& cut) {
        Holes found;
        const auto first = [](float share, std::uint32_t side) {
            return static_cast<std::uint32_t>(std::floor(share * static_cast<float>(side)));
        };
        const auto last = [](float share, std::uint32_t side) {
            return std::min(static_cast<std::uint32_t>(std::ceil(share * static_cast<float>(side))), side);
        };
        for (auto y = first(cut.first[1], picture.height); y < last(cut.last[1], picture.height); ++y) {
            for (auto x = first(cut.first[0], picture.width); x < last(cut.last[0], picture.width); ++x) {
                const auto solid = picture.points[std::size_t{y} * picture.width + x][3];
                found.least = std::min(found.least, solid);
                found.has_between = found.has_between || (solid > 8 && solid < 247);
            }
        }
        return found;
    }
};

/// The cheapest way to draw it that looks the same.
void settle_solidity(ModelPack::Material& made, const Model::Material& from, const Holes& holes) {
    made.solidity = from.is_see_through ? Solidity::kSeeThrough : from.cut_below > 0 ? Solidity::kCut : Solidity::kSolid;
    made.cut_below = from.cut_below;
    if (made.solidity == Solidity::kSeeThrough && from.color[3] >= 1.0F && !holes.has_between) {
        made.solidity = Solidity::kCut;
        made.cut_below = 0.5F;
    }
    if (made.solidity == Solidity::kCut && static_cast<float>(holes.least) / 255 * from.color[3] >= made.cut_below) {
        made.solidity = Solidity::kSolid;
    }
    if (made.solidity == Solidity::kSolid) {
        made.cut_below = 0;
    }
}

/// The pictures that one model hands to the desk.
class Wishes {
public:
    Wishes(Model& model, std::span<const Pixels> pictures, PackDesk& desk) : pictures_(pictures) {
        const auto uses = PictureUse::cut_to_used(model);
        for (std::size_t i = 0; i < model.materials.size(); ++i) {
            add(model.materials[i], uses[i], desk);
        }
    }

    /// Its materials with their places, and the pages that they need.
    [[nodiscard]] ModelPack pack(const PackDesk::Painted& painted) const {
        ModelPack pack{.pages = {}, .materials = materials_, .used_share = painted.used_share};
        std::map<std::uint16_t, std::uint16_t> known;
        const auto place = [&](const std::optional<std::size_t>& number) {
            if (!number) {
                return ModelPack::Place{};
            }
            auto found = painted.places[*number];
            const auto [page, is_new] = known.try_emplace(found.page, static_cast<std::uint16_t>(known.size()));
            if (is_new) {
                pack.pages.push_back(painted.pages[found.page]);
            }
            found.page = page->second;
            return found;
        };
        for (std::size_t i = 0; i < wanted_.size(); ++i) {
            pack.materials[i].color = place(wanted_[i].color);
            pack.materials[i].slope = place(wanted_[i].slope);
            pack.materials[i].mixed = place(wanted_[i].mixed);
        }
        return pack;
    }

private:
    struct Wanted {
        std::optional<std::size_t> color, slope, mixed;
    };

    [[nodiscard]] const Pixels& picture(std::optional<std::uint32_t> number) const {
        static const Pixels kNothing;
        return number && *number < pictures_.size() ? pictures_[*number] : kNothing;
    }

    void add(const Model::Material& from, const PictureUse& use, PackDesk& desk) {
        auto& want = wanted_.emplace_back();
        auto& made = materials_.emplace_back();
        Holes holes;
        if (const auto& color = picture(from.color_picture); !color.points.empty()) {
            holes = Holes::in(color, use.cut);
            want.color = desk.add(color, PictureKind::kColor, use);
        }
        if (const auto& slope = picture(from.normal_picture); !slope.points.empty()) {
            want.slope = desk.add(slope, PictureKind::kSlope, use);
        }
        const auto& surface = picture(from.surface_picture);
        const auto& shade = picture(from.shade_picture);
        if (!surface.points.empty() || !shade.points.empty()) {
            const auto [known, is_new] = mixed_.try_emplace({&surface, &shade});
            if (is_new) {
                known->second = MixedPicture::of(surface, shade);
            }
            want.mixed = desk.add(known->second, PictureKind::kMixed, use);
        }
        settle_solidity(made, from, holes);
        made.has_two_sides = from.has_two_sides;
        made.roughness = from.roughness;
        // Without its picture "metal everywhere" would be the worst guess.
        made.metal = from.surface_picture && surface.points.empty() ? 0.0F : from.metal;
        made.tint = from.color;
        made.glow = from.glow;
    }

    std::span<const Pixels> pictures_;
    std::vector<ModelPack::Material> materials_;
    std::vector<Wanted> wanted_;
    /// The desk points to them.
    std::map<std::pair<const Pixels*, const Pixels*>, Pixels> mixed_;
};

}  // namespace

ModelPack PackMaker::make(Model& model, std::span<const Pixels> pictures) {
    PackDesk desk;
    const Wishes wishes{model, pictures, desk};
    return wishes.pack(desk.paint());
}

std::vector<ModelPack> PackMaker::make_shared(std::span<const Thing> things) {
    PackDesk desk;
    std::deque<Wishes> wishes;
    for (const auto& thing : things) {
        wishes.emplace_back(thing.model, thing.pictures, desk);
    }
    const auto painted = desk.paint();
    std::vector<ModelPack> packs;
    std::ranges::transform(wishes, std::back_inserter(packs), [&](const Wishes& one) { return one.pack(painted); });
    return packs;
}

}  // namespace vw::scan
