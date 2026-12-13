#include <VWClientCore/Look/PersonColors.hpp>

#include <VWClientCore/Look/Tone.hpp>

#include <algorithm>
#include <limits>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlot;
using avatar::Vector3;

/// As VWPersonSurfaceKind in PeopleShaderTypes.h.
constexpr std::uint32_t kSkinKind = 1;
constexpr std::uint32_t kHairKind = 2;

/// Brows are a little darker than the hair that goes with them.
constexpr float kBrowsOfHair = 0.7F;
/// Very dark pictures hold too little to become as light as anybody may like.
constexpr float kStrongestDye = 60.0F;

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

float ratio(float wanted, float now) {
    return std::min(wanted / std::max(now, 1e-4F), kStrongestDye);
}

}  // namespace

std::vector<std::size_t> PersonColors::parts_of(const PersonFile& file) {
    // Brows and lashes are the only ones that blend with what is behind them.
    std::vector<bool> blends(file.surfaces().size(), false);
    const auto& level = file.levels().front();
    for (std::uint32_t i = level.soft.first; i < level.soft.first + level.soft.count; ++i) {
        blends[file.points()[level.points.first + file.indices()[i]].surface] = true;
    }
    std::vector<std::size_t> parts;
    for (std::size_t i = 0; i < file.surfaces().size(); ++i) {
        const auto& surface = file.surfaces()[i];
        parts.push_back(surface.piece > 0             ? surface.piece
                        : surface.kind == kSkinKind   ? kSkin
                        : surface.kind != kHairKind   ? 0
                        : blends[i]                   ? kBrows
                                                      : kHair);
    }
    return parts;
}

PersonColors::PersonColors(const PersonFile& file, std::span<const Vector3> pictures)
    : pieces_(file.pieces()) {
    const auto parts = parts_of(file);
    const auto& level = file.levels().front();
    std::array<Vector3, kParts> sums{};
    std::array<float, kParts> counts{};
    std::array<Reach, kParts> reaches;
    for (const auto& point : std::span{file.points()}.subspan(level.points.first, level.points.count)) {
        const auto part = parts[point.surface];
        const auto& picture = pictures[point.surface];
        const auto tint = [&](std::size_t color) {
            const auto root = static_cast<float>(point.tint[color]) / 255.0F;
            return root * root;
        };
        sums[part] = sums[part] + Vector3{tint(0) * picture.x, tint(1) * picture.y, tint(2) * picture.z};
        counts[part] += 1.0F;
        reaches[part].add(file.low().y + file.size().y * static_cast<float>(point.place[1]) / 65535.0F);
    }
    for (std::size_t part = 1; part < kParts; ++part) {
        if (counts[part] > 0.0F) {
            averages_[part] = sums[part] * (1.0F / counts[part]);
        }
    }
    for (std::size_t i = 0; i < pieces_.size(); ++i) {
        slots_.push_back(reaches[i + 1].slot(file.shape().eye_height()));
    }
}

PersonColors::Dyes PersonColors::dyes_for(const AvatarLook& look) const {
    Dyes dyes;
    dyes.fill({1.0F, 1.0F, 1.0F});
    for (std::size_t i = 0; i < pieces_.size(); ++i) {
        const auto tint = look.item(slots_[i]).tint;
        dyes[i + 1] = tint == AvatarLook::kAsMade ? pieces_[i].dyes[0] : dye(i + 1, tint);
    }
    dyes[kSkin] = dye(kSkin, look.item(LookSlot::Skin).tint);
    const auto hair = look.item(LookSlot::Hair).tint;
    dyes[kHair] = dye(kHair, hair);
    const auto brows = look.item(LookSlot::Eyebrows).tint;
    dyes[kBrows] = brows != AvatarLook::kAsMade  ? dye(kBrows, brows)
                   : hair != AvatarLook::kAsMade ? dye(kBrows, hair) * kBrowsOfHair
                                                 : dyes[kBrows];
    return dyes;
}

Vector3 PersonColors::dye(std::size_t part, std::uint32_t tint) const {
    if (tint == AvatarLook::kAsMade || !averages_[part]) {
        return {1.0F, 1.0F, 1.0F};
    }
    const auto wanted = Tone::to_light(tint);
    const auto& now = *averages_[part];
    return {ratio(wanted.x, now.x), ratio(wanted.y, now.y), ratio(wanted.z, now.z)};
}

}  // namespace vw::client
