#include <VWClientCore/Look/PersonColors.hpp>

#include <VWClientCore/Look/EyePicture.hpp>
#include <VWClientCore/Look/Tone.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlot;
using avatar::Vector3;

/// As VWPersonSurfaceKind in PeopleShaderTypes.h.
constexpr std::uint32_t kSkinKind = 1;
constexpr std::uint32_t kHairKind = 2;
constexpr std::uint32_t kWetKind = 3;

/// Brows and beards are a little darker than the hair that goes with them.
constexpr float kBrowsOfHair = 0.7F;
/// As with all hair, darker also means a stronger color: blond becomes brown and not khaki.
constexpr float kBrowsStrength = 1.25F;
/// Skin that is darker than this hardly ever goes with light eyes.
constexpr float kDarkSkin = 0.1F;
constexpr std::uint32_t kDarkEyes = 0x4A'2C'17;
/// Very dark pictures hold too little to become as light as anybody may like.
constexpr float kStrongestDye = 60.0F;
/// Skin that is darker than this share of the average has hair on it.
constexpr float kBareSkin = 0.6F;
/// A tongue is skin too, but nobody wants it in another color.
constexpr float kTallestTongue = 0.08F;

/// From where to where something reaches, in metres above the ground.
struct Reach {
    float low = std::numeric_limits<float>::max();
    float high = 0.0F;

    void add(float height) {
        low = std::min(low, height);
        high = std::max(high, height);
    }

    /// The people files do not say where a piece is worn, but how high it reaches does.
    [[nodiscard]] LookSlot slot(float eye_height) const {
        const auto from = low / eye_height;
        const auto to = high / eye_height;
        if (to < 0.3F) {
            return LookSlot::Shoes;
        }
        if (from > 0.85F) {
            return LookSlot::Hat;
        }
        if (to < 0.75F) {
            return LookSlot::Bottom;
        }
        return from < 0.4F ? LookSlot::Outfit : LookSlot::Top;
    }
};

float ratio(float wanted, float now) { return wanted / std::max(now, 1e-4F); }

Vector3 brows_of(const Vector3& hair) {
    const auto most = std::max({hair.x, hair.y, hair.z, 1e-4F});
    const auto darker = [&](float light) { return kBrowsOfHair * most * std::pow(light / most, kBrowsStrength); };
    return {darker(hair.x), darker(hair.y), darker(hair.z)};
}

float brightness(const Vector3& light) { return 0.2126F * light.x + 0.7152F * light.y + 0.0722F * light.z; }

/// The average of one part. Skin also holds beards and hairlines, which are much darker and
/// must not count.
class Average {
public:
    void add(const PersonColors::Seen& seen) { all_.push_back(seen); }

    [[nodiscard]] std::optional<Vector3> value(float share_of_mean) const {
        auto mean = above(0.0F);
        for (int i = 0; i < 2 && mean && share_of_mean > 0.0F; ++i) {
            mean = above(brightness(*mean) * share_of_mean);
        }
        return mean;
    }

private:
    [[nodiscard]] std::optional<Vector3> above(float least) const {
        Vector3 sum;
        float weight = 0.0F;
        for (const auto& [light, solid] : all_) {
            if (brightness(light) >= least) {
                sum = sum + light * solid;
                weight += solid;
            }
        }
        return weight > 0.0F ? std::optional{sum * (1.0F / weight)} : std::nullopt;
    }

    std::vector<PersonColors::Seen> all_;
};

/// The heights that the points of each surface reach, in metres.
std::vector<Reach> reaches_of(const PersonFile& file) {
    std::vector<Reach> reaches(file.surfaces().size());
    const auto& points = file.levels().front().points;
    for (const auto& point : std::span{file.points()}.subspan(points.first, points.count)) {
        reaches[point.surface].add(file.low().y + file.size().y * static_cast<float>(point.place[1]) / 65535.0F);
    }
    return reaches;
}

}  // namespace

std::vector<std::size_t> PersonColors::parts_of(const PersonFile& file) {
    // Brows and lashes are the only ones that blend with what is behind them.
    std::vector<bool> blends(file.surfaces().size(), false);
    const auto& level = file.levels().front();
    for (std::uint32_t i = level.soft.first; i < level.soft.first + level.soft.count; ++i) {
        blends[file.points()[level.points.first + file.indices()[i]].surface] = true;
    }
    const auto reaches = reaches_of(file);
    // The eyes are above the teeth.
    float eyes = 0.0F;
    for (std::size_t i = 0; i < reaches.size(); ++i) {
        eyes = file.surfaces()[i].kind == kWetKind ? std::max(eyes, reaches[i].high) : eyes;
    }
    // The brows are above the lashes, which stay as they are.
    float brows = 0.0F;
    for (std::size_t i = 0; i < blends.size(); ++i) {
        brows = blends[i] ? std::max(brows, reaches[i].high) : brows;
    }
    std::vector<std::size_t> parts;
    for (std::size_t i = 0; i < file.surfaces().size(); ++i) {
        const auto& surface = file.surfaces()[i];
        const bool is_tongue = reaches[i].high > 0.0F && reaches[i].high - reaches[i].low < kTallestTongue;
        parts.push_back(surface.piece > 0           ? surface.piece
                        : surface.kind == kSkinKind ? (is_tongue ? 0 : kSkin)
                        : surface.kind == kWetKind  ? (eyes > 0.0F && reaches[i].high == eyes ? kEyes : 0)
                        : surface.kind != kHairKind ? 0
                        : !blends[i]                ? kHair
                        : reaches[i].high >= brows  ? kBrows
                                                    : 0);
    }
    return parts;
}

PersonColors::PersonColors(const PersonFile& file, std::span<const Seen> seen) : pieces_(file.pieces()) {
    const auto parts = parts_of(file);
    const auto reaches = reaches_of(file);
    const auto first = file.levels().front().points.first;
    std::array<Average, kParts> averages;
    for (std::size_t i = 0; i < seen.size(); ++i) {
        const auto& point = file.points()[first + i];
        const auto part = parts[point.surface];
        if (part != kEyes || EyePicture::is_iris(static_cast<float>(point.uv[0]) / 65535.0F,
                                                 static_cast<float>(point.uv[1]) / 65535.0F)) {
            averages[part].add(seen[i]);
        }
    }
    for (std::size_t part = 1; part < kParts; ++part) {
        averages_[part] = averages[part].value(part == kSkin ? kBareSkin : 0.0F);
    }
    std::array<Reach, kParts> worn;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        // Some only belong to the simpler levels.
        if (reaches[i].low <= reaches[i].high) {
            worn[parts[i]].add(reaches[i].low);
            worn[parts[i]].add(reaches[i].high);
        }
    }
    for (std::size_t i = 0; i < pieces_.size(); ++i) {
        slots_.push_back(worn[i + 1].slot(file.shape().eye_height()));
    }
}

PersonColors::Dyes PersonColors::dyes_for(const AvatarLook& look) const {
    Dyes dyes;
    dyes.fill({{1.0F, 1.0F, 1.0F}, false});
    for (std::size_t i = 0; i < pieces_.size(); ++i) {
        const auto tint = look.item(slots_[i]).tint;
        dyes[i + 1].color = tint == AvatarLook::kAsMade ? pieces_[i].dyes[0] : piece_dye(i + 1, tint);
    }
    const auto replace = [&](std::size_t part, const Vector3& color) { dyes[part] = {color, true}; };
    const auto skin = look.item(LookSlot::Skin).tint;
    const auto hair = look.item(LookSlot::Hair).tint;
    const auto brows = look.item(LookSlot::Eyebrows).tint;
    const bool has_hair_color = hair != AvatarLook::kAsMade;
    if (skin != AvatarLook::kAsMade || has_hair_color) {
        replace(kSkin, color(kSkin, skin));
    }
    if (has_hair_color) {
        replace(kHair, Tone::to_light(hair));
        replace(kBrows, brows_of(Tone::to_light(hair)));
    }
    if (brows != AvatarLook::kAsMade) {
        replace(kBrows, Tone::to_light(brows));
    }
    if (const auto eyes = look.item(LookSlot::Eyes).tint; eyes != AvatarLook::kAsMade) {
        replace(kEyes, Tone::to_light(eyes));
    } else if (skin != AvatarLook::kAsMade && averages_[kEyes]) {
        const auto own = Tone::to_color(*averages_[kEyes]);
        if (const auto best = eyes_for(own, skin); best != own) {
            replace(kEyes, Tone::to_light(best));
        }
    }
    return dyes;
}

std::uint32_t PersonColors::eyes_for(std::uint32_t own, std::uint32_t skin) {
    const bool are_light = brightness(Tone::to_light(own)) > 2.0F * brightness(Tone::to_light(kDarkEyes));
    return are_light && brightness(Tone::to_light(skin)) < kDarkSkin ? kDarkEyes : own;
}

Vector3 PersonColors::growth_for(const AvatarLook& look) const {
    return brows_of(color(averages_[kHair] ? kHair : kBrows, look.item(LookSlot::Hair).tint));
}

Vector3 PersonColors::piece_dye(std::size_t part, std::uint32_t tint) const {
    if (!averages_[part]) {
        return {1.0F, 1.0F, 1.0F};
    }
    const auto wanted = Tone::to_light(tint);
    const auto& now = *averages_[part];
    const Vector3 dye{ratio(wanted.x, now.x), ratio(wanted.y, now.y), ratio(wanted.z, now.z)};
    // All three by the same amount, as the hue would change otherwise.
    return dye * std::min(kStrongestDye / std::max({dye.x, dye.y, dye.z, 1e-4F}), 1.0F);
}

Vector3 PersonColors::color(std::size_t part, std::uint32_t tint) const {
    return tint == AvatarLook::kAsMade ? averages_[part].value_or(Vector3{}) : Tone::to_light(tint);
}

}  // namespace vw::client
