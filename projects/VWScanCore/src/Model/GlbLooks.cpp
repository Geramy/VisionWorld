#include "GlbLooks.hpp"

#include "GlbNumbers.hpp"

#include <VWScanCore/Model/PictureSize.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::scan {
namespace {

float share(flexbuffers::Reference value, float otherwise) {
    return std::clamp(GlbNumbers::real(value, otherwise), 0.0F, 1.0F);
}

GlbLooks::Places places_of(flexbuffers::Reference texture) {
    GlbLooks::Places places;
    if (texture.IsNull()) {
        return places;
    }
    const auto found = texture.AsMap();
    auto set = GlbNumbers::whole(found["texCoord"]).value_or(0);
    const auto change = found["extensions"].AsMap()["KHR_texture_transform"].AsMap();
    set = GlbNumbers::whole(change["texCoord"]).value_or(set);
    places.list = "TEXCOORD_" + std::to_string(set);
    places.offset = GlbNumbers::list<2>(change["offset"], places.offset);
    places.scale = GlbNumbers::list<2>(change["scale"], places.scale);
    places.turn = GlbNumbers::real(change["rotation"], 0.0F);
    return places;
}

}  // namespace

std::array<float, 2> GlbLooks::Places::of(const std::array<float, 2>& point) const {
    const std::array scaled{point[0] * scale[0], point[1] * scale[1]};
    const float c = std::cos(turn);
    const float s = std::sin(turn);
    return {offset[0] + scaled[0] * c + scaled[1] * s, offset[1] + scaled[1] * c - scaled[0] * s};
}

const GlbLooks::Look& GlbLooks::look_of(std::optional<std::size_t> material) {
    auto found = looks_.find(material);
    if (found == looks_.end()) {
        Look look;
        if (material) {
            look = make(*material);
        } else {
            look.material = model_.materials.size();
            model_.materials.emplace_back();
        }
        found = looks_.emplace(material, std::move(look)).first;
    }
    return found->second;
}

GlbLooks::Look GlbLooks::make(std::size_t material) {
    const flexbuffers::Map found = data_.entry("materials", material);
    const auto surface = found["pbrMetallicRoughness"].AsMap();
    Model::Material made;
    made.color = GlbNumbers::list<4>(surface["baseColorFactor"], made.color);
    std::ranges::transform(made.color, made.color.begin(), [](float c) { return std::clamp(c, 0.0F, 1.0F); });
    made.glow = GlbNumbers::list<3>(found["emissiveFactor"], {});
    std::ranges::transform(made.glow, made.glow.begin(), [](float c) { return std::clamp(c, 0.0F, 1.0F); });
    // Without its picture a glow would cover the whole surface.
    if (!found["emissiveTexture"].IsNull()) {
        made.glow = {};
    }
    made.metal = share(surface["metallicFactor"], 1.0F);
    made.roughness = share(surface["roughnessFactor"], 1.0F);
    const auto surface_texture = surface["metallicRoughnessTexture"];
    const std::array textures{surface["baseColorTexture"], found["normalTexture"], surface_texture,
                              found["occlusionTexture"]};
    // A point of a model has one place for all its pictures: that of the first.
    const auto first = std::ranges::find_if(textures, [](const auto& texture) { return !texture.IsNull(); });
    const auto places = first != textures.end() ? places_of(*first) : Places{};
    const std::array wanted{&made.color_picture, &made.normal_picture, &made.surface_picture, &made.shade_picture};
    for (std::size_t i = 0; i < textures.size(); ++i) {
        if (!textures[i].IsNull() && places_of(textures[i]) == places) {
            *wanted[i] = picture(textures[i]);
        } else if (!textures[i].IsNull()) {
            ++model_.missing_pictures;
        }
    }
    // Without its picture "metal everywhere" would be the worst guess.
    if (!made.surface_picture && !surface_texture.IsNull()) {
        made.metal = 0.0F;
    }
    const auto mode = found["alphaMode"].AsString().str();
    made.is_see_through = mode == "BLEND";
    made.cut_below = mode == "MASK" ? share(found["alphaCutoff"], 0.5F) : 0.0F;
    made.has_two_sides = found["doubleSided"].AsBool();
    model_.materials.push_back(made);
    return {.material = model_.materials.size() - 1, .places = places};
}

std::optional<std::uint32_t> GlbLooks::picture(flexbuffers::Reference texture) {
    if (texture.IsNull()) {
        return std::nullopt;
    }
    const auto number = GlbNumbers::needed(texture.AsMap()["index"]);
    const auto image = GlbNumbers::whole(data_.entry("textures", number)["source"]);
    if (!image) {
        ++model_.missing_pictures;
        return std::nullopt;
    }
    const auto known = pictures_.find(*image);
    return known != pictures_.end() ? known->second : pictures_.emplace(*image, read(*image)).first->second;
}

std::optional<std::uint32_t> GlbLooks::read(std::size_t image) {
    const flexbuffers::Map found = data_.entry("images", image);
    if (!found["uri"].IsNull()) {
        ++model_.missing_pictures;
        return std::nullopt;
    }
    const ByteView file = data_.view(GlbNumbers::needed(found["bufferView"]));
    const auto size = picture_size(file);
    if (!size) {
        ++model_.missing_pictures;
        return std::nullopt;
    }
    if (std::max(size->width, size->height) > data_.limits().picture_side) {
        throw ModelStop{ModelTrouble::kPictureTooLarge};
    }
    model_.pictures.emplace_back(file.begin(), file.end());
    return static_cast<std::uint32_t>(model_.pictures.size() - 1);
}

}  // namespace vw::scan
