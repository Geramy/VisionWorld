#include <VWClientCore/Look/SkinLayout.hpp>

#include <VWClientCore/Look/PersonColors.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <span>

namespace vw::client {
namespace {

using Area = SkinLayout::Area;

constexpr Area kWhole{0.0F, 0.0F, 1.0F, 1.0F};

/// tools/avatar/packing/textures.py cuts on a grid of so many steps, one step around what is used.
constexpr float kSteps = 256.0F;
constexpr Area kUsedHead{0.0118F, 0.0261F, 0.9935F, 0.9881F};

/// The cut of a body depends on its clothes. The left hand and the neck always show, and this is
/// where they lie in the whole skin.
constexpr float kHandLeft = 0.57027F;
constexpr float kHandRight = 0.763F;
constexpr float kHandBottom = 0.98895F;
constexpr float kNeckTop = 0.0317F;

/// The tiles of tools/avatar/people/levels.py.
constexpr float kTile = 1024.0F;
constexpr Area kHeadTile{2 / kTile, 514 / kTile, 510 / kTile, 1022 / kTile};
constexpr Area kBodyTile{514 / kTile, 514 / kTile, 1022 / kTile, 1022 / kTile};

/// What the points of a surface use of its picture.
struct Used {
    Area area{1.0F, 1.0F, 0.0F, 0.0F};
    float lowest = std::numeric_limits<float>::max();

    void add(const PersonFile::Point& point) {
        const auto u = static_cast<float>(point.uv[0]) / 65535.0F;
        const auto v = static_cast<float>(point.uv[1]) / 65535.0F;
        area = {std::min(area.left, u), std::min(area.top, v), std::max(area.right, u), std::max(area.bottom, v)};
        lowest = std::min(lowest, static_cast<float>(point.place[1]));
    }
    [[nodiscard]] bool has_any() const { return area.right > area.left && area.bottom > area.top; }
};

bool is_of_left_hand(const PersonFile::Point& point) {
    const auto strongest = std::ranges::max_element(point.weights) - point.weights.begin();
    const auto bone = static_cast<avatar::Bone>(point.bones[static_cast<std::size_t>(strongest)]);
    return bone >= avatar::Bone::LeftHand && bone <= avatar::Bone::LeftLittleDistal;
}

std::span<const PersonFile::Point> finest(const PersonFile& file) {
    const auto& points = file.levels().front().points;
    return std::span{file.points()}.subspan(points.first, points.count);
}

/// From where to where one side of the cut reaches, when `low` and `high` of the picture are known.
std::pair<float, float> cut_between(float low, float known_low, float high, float known_high) {
    const auto size = (known_high - known_low) / (high - low);
    const auto first = known_low - low * size;
    return {std::round(first * kSteps) / kSteps, std::round((first + size) * kSteps) / kSteps};
}

std::optional<Area> body_cut(const PersonFile& file, std::size_t surface, const Area& used) {
    Used hand;
    for (const auto& point : finest(file)) {
        if (point.surface == surface && is_of_left_hand(point)) {
            hand.add(point);
        }
    }
    if (!hand.has_any() || hand.area.bottom <= used.top) {
        return std::nullopt;
    }
    const auto [left, right] = cut_between(hand.area.left, kHandLeft, hand.area.right, kHandRight);
    const auto [top, bottom] = cut_between(used.top, kNeckTop, hand.area.bottom, kHandBottom);
    const Area cut{left, top, right, bottom};
    const bool is_inside = left >= 0.0F && top >= 0.0F && right <= 1.0F && bottom <= 1.0F;
    return is_inside ? std::optional{cut} : std::nullopt;
}

Area within(const Area& cut, const Area& part) {
    const auto wide = cut.right - cut.left;
    const auto high = cut.bottom - cut.top;
    return {cut.left + part.left * wide, cut.top + part.top * high, cut.left + part.right * wide,
            cut.top + part.bottom * high};
}

}  // namespace

std::vector<SkinLayout::Piece> SkinLayout::of(const PersonFile& file) {
    const auto parts = PersonColors::parts_of(file);
    std::vector<Used> used(parts.size());
    for (const auto& point : finest(file)) {
        used[point.surface].add(point);
    }
    std::vector<std::size_t> near;
    std::vector<std::size_t> far;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (parts[i] == PersonColors::kSkin && !file.surfaces()[i].color.empty()) {
            (used[i].has_any() ? near : far).push_back(i);
        }
    }
    if (near.size() != 3) {
        return {};
    }
    // The body reaches down to the feet, the rest of the head to the neck, and the face to the chin.
    std::ranges::sort(near, {}, [&](std::size_t surface) { return used[surface].lowest; });
    const auto body = body_cut(file, near[0], used[near[0]].area);
    if (!body) {
        return {};
    }
    // Heads are never covered, so their cuts are the same for everybody.
    std::vector<Piece> pieces{{Part::Head, near[1], kHead, kWhole},
                              {Part::Body, near[0], *body, kWhole},
                              {Part::Face, near[2], kFace, kWhole}};
    const auto used_body = within(*body, used[near[0]].area);
    for (const auto surface : far) {
        pieces.push_back({Part::Far, surface, kUsedHead, kHeadTile});
        pieces.push_back({Part::Far, surface, used_body, kBodyTile});
    }
    return pieces;
}

}  // namespace vw::client
