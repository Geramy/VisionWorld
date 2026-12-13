#include "ByteReader.hpp"
#include "Growth.hpp"
#include "SurfaceNormals.hpp"

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/FormFile.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <string_view>

namespace vw::client {

using namespace body;
using avatar::AvatarLook;
using avatar::Bone;
using avatar::LookSlider;
using avatar::LookSlot;
using avatar::Skeleton;

namespace {

constexpr std::string_view kMark = "VWFORMED";
constexpr std::uint32_t kNoSlot = 0xFFFF'FFFF;
constexpr std::uint32_t kMaxMoves = 4'000'000;
/// No slider moves a point further, in metres.
constexpr float kFarthest = 1.0F;
constexpr float kMoveSteps = 32767.0F;
constexpr float kPlaceSteps = 65535.0F;
constexpr std::array kLoose{Bone::LeftEye, Bone::RightEye, Bone::Jaw};

struct Counts {
    std::uint32_t slots, surfaces, slides, moves;
};

/// FNV-1a over words of four bytes, as in tools/avatar/packing/form_file.py.
std::uint64_t fingerprint(const std::vector<PersonFile::Point>& points) {
    std::uint64_t value = 0xCBF2'9CE4'8422'2325U;
    for (const auto& point : points) {
        std::array<std::uint32_t, sizeof(point) / 4> words;
        std::memcpy(words.data(), &point, sizeof(point));
        for (const auto word : words) {
            value = (value ^ word) * 0x100'0000'01B3U;
        }
    }
    return value;
}

bool is_close(const Vector3& offset) {
    return std::abs(offset.x) < kFarthest && std::abs(offset.y) < kFarthest && std::abs(offset.z) < kFarthest;
}

Vector3 place_of(const PersonFile& person, const PersonFile::Point& point) {
    const auto& [x, y, z] = point.place;
    return person.low() + Vector3{static_cast<float>(x) * person.size().x, static_cast<float>(y) * person.size().y,
                                  static_cast<float>(z) * person.size().z} *
                              (1.0F / kPlaceSteps);
}

float lowest_of(const std::vector<Vector3>& places) {
    return std::ranges::min(places, {}, &Vector3::y).y;
}

/// Moves all points with the bones that they hang on.
void grow(std::vector<Vector3>& places, const std::vector<PersonFile::Point>& points, const Growth& growth) {
    for (std::size_t i = 0; i < places.size(); ++i) {
        Vector3 sum;
        for (std::size_t k = 0; k < points[i].bones.size(); ++k) {
            if (points[i].weights[k] > 0) {
                sum = sum + growth.moved(points[i].bones[k], places[i]) *
                                (static_cast<float>(points[i].weights[k]) / 255.0F);
            }
        }
        places[i] = sum;
    }
}

/// Puts the soles back to where they were, and the bones with them.
BodyShape stand(std::vector<Vector3>& places, const BodyShape& shape, float sole) {
    const Vector3 up{0.0F, sole - lowest_of(places), 0.0F};
    for (auto& place : places) {
        place = place + up;
    }
    BodyShape::Places bones;
    for (std::size_t i = 0; i < bones.size(); ++i) {
        bones[i] = shape.place(Skeleton::kBones.id_at(i)) + up;
    }
    return BodyShape{bones};
}

void write_places(FormedBody& body, const std::vector<Vector3>& places) {
    constexpr auto kFar = std::numeric_limits<float>::max();
    Vector3 low{kFar, kFar, kFar};
    Vector3 high{-kFar, -kFar, -kFar};
    for (const auto& place : places) {
        low = {std::min(low.x, place.x), std::min(low.y, place.y), std::min(low.z, place.z)};
        high = {std::max(high.x, place.x), std::max(high.y, place.y), std::max(high.z, place.z)};
    }
    body.low = low;
    body.size = high - low;
    const auto step = [](float at, float from, float size) {
        return static_cast<std::uint16_t>(std::lround(std::clamp((at - from) / size, 0.0F, 1.0F) * kPlaceSteps));
    };
    for (std::size_t i = 0; i < places.size(); ++i) {
        body.points[i].place = {step(places[i].x, low.x, body.size.x), step(places[i].y, low.y, body.size.y),
                                step(places[i].z, low.z, body.size.z)};
    }
}

}  // namespace

std::optional<FormFile> FormFile::read(std::span<const std::byte> bytes, const PersonFile& person) {
    ByteReader reader{bytes};
    const auto mark = reader.take<std::array<char, kMark.size()>>();
    const auto version = reader.take<std::uint32_t>();
    const auto print = reader.take<std::uint64_t>();
    const auto counts = reader.take<Counts>();
    FormFile file;
    file.move_size_ = reader.take<float>();
    if (!reader.is_good() || !std::ranges::equal(mark, kMark) || version != kVersion ||
        counts.slots != Skeleton::kSlots.size() || counts.surfaces != person.surfaces().size() ||
        counts.slides > 2 * Skeleton::kSliders.size() || counts.moves > kMaxMoves ||
        print != fingerprint(person.points())) {
        return std::nullopt;
    }
    file.colors_ = reader.take<decltype(file.colors_)>();
    for (std::uint32_t i = 0; i < counts.surfaces; ++i) {
        const auto slot = reader.take<std::uint32_t>();
        if (slot != kNoSlot && slot >= Skeleton::kSlots.size()) {
            return std::nullopt;
        }
        file.slots_.push_back(slot == kNoSlot ? std::nullopt : std::optional{static_cast<LookSlot>(slot)});
    }
    file.slides_ = reader.take_many<Slide>(counts.slides);
    file.moves_ = reader.take_many<Move>(counts.moves);
    return reader.is_finished() && file.is_sound(person.points().size()) ? std::optional{std::move(file)}
                                                                         : std::nullopt;
}

bool FormFile::is_sound(std::size_t points) const {
    const auto is_light = [](float share) { return share >= 0.0F && share <= 1.0F; };
    return move_size_ > 0.0F && move_size_ < kFarthest &&
           std::ranges::all_of(colors_,
                               [&](const Vector3& c) { return is_light(c.x) && is_light(c.y) && is_light(c.z); }) &&
           std::ranges::all_of(slides_, [&](const Slide& slide) {
               if (slide.slider >= Skeleton::kSliders.size() || slide.is_high > 1 ||
                   slide.moves.first > moves_.size() || slide.moves.count > moves_.size() - slide.moves.first) {
                   return false;
               }
               std::size_t last = 0;
               for (const auto& move : std::span{moves_}.subspan(slide.moves.first, slide.moves.count)) {
                   last += move.step;
               }
               return last < points && std::ranges::all_of(slide.bones, is_close);
           });
}

bool FormFile::has(LookSlider slider) const {
    const auto is_it = [&](const auto& record) { return static_cast<LookSlider>(record.slider) == slider; };
    return std::ranges::any_of(slides_, is_it) || std::ranges::any_of(Skeleton::kSliderLengths, is_it);
}

std::optional<Vector3> FormFile::color_of(LookSlot slot) const {
    const auto& color = colors_[static_cast<std::size_t>(slot)];
    return color == Vector3{} ? std::nullopt : std::optional{color};
}

Vector3 FormFile::offset_of(const Move& move) const {
    const auto& [x, y, z] = move.offset;
    return Vector3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)} * (move_size_ / kMoveSteps);
}

float FormFile::amount_of(const Slide& slide, const AvatarLook& look) {
    const auto amount = look.slider(static_cast<LookSlider>(slide.slider));
    return std::max(slide.is_high != 0 ? amount : -amount, 0.0F);
}

float FormFile::broader(const PersonFile& person, LookSlider slider, bool is_high) const {
    const auto spread = [&](std::size_t at, const Vector3& moved) {
        const auto& point = person.points()[at];
        const auto away = place_of(person, point) + moved - person.shape().place(Bone::Hips);
        return Bone{point.bones[0]} <= Bone::UpperChest ? away.x * away.x + away.z * away.z : 0.0F;
    };
    float before = 0.0F;
    for (std::size_t i = 0; i < person.points().size(); ++i) {
        before += spread(i, {});
    }
    float after = before;
    for (const auto& slide : slides_) {
        const bool is_it = static_cast<LookSlider>(slide.slider) == slider && (slide.is_high != 0) == is_high;
        std::size_t at = 0;
        for (const auto& move : std::span{moves_}.subspan(slide.moves.first, is_it ? slide.moves.count : 0)) {
            at += move.step;
            after += spread(at, offset_of(move)) - spread(at, {});
        }
    }
    return before > 0.0F ? std::sqrt(after / before) : 1.0F;
}

FormedBody FormFile::apply(const PersonFile& person, const AvatarLook& look) const {
    FormedBody body{person.shape(), person.low(), person.size(), person.move_size(), person.points()};
    std::vector<Vector3> places(body.points.size());
    std::ranges::transform(body.points, places.begin(), [&](const auto& point) { return place_of(person, point); });
    const auto before = places;

    BodyShape::Places bones;
    for (std::size_t i = 0; i < bones.size(); ++i) {
        bones[i] = person.shape().place(Skeleton::kBones.id_at(i));
    }
    bool is_changed = false;
    for (const auto& slide : slides_) {
        const auto amount = amount_of(slide, look);
        if (amount == 0.0F) {
            continue;
        }
        is_changed = true;
        std::size_t point = 0;
        for (const auto& move : std::span{moves_}.subspan(slide.moves.first, slide.moves.count)) {
            point += move.step;
            places[point] = places[point] + offset_of(move) * amount;
        }
        for (std::size_t i = 0; i < kLoose.size(); ++i) {
            auto& place = bones[static_cast<std::size_t>(kLoose[i])];
            place = place + slide.bones[i] * amount;
        }
    }
    const Growth growth{BodyShape{bones}, look};
    if (!is_changed && !growth.changes_anything()) {
        return body;
    }
    if (growth.changes_anything()) {
        grow(places, body.points, growth);
        body.move_size *= growth.larger(Bone::Head);
    }
    body.shape = stand(places, growth.shape(), lowest_of(before));
    write_places(body, places);

    const SurfaceNormals surface{person};
    const auto old_normals = surface.of(before);
    const auto new_normals = surface.of(places);
    for (std::size_t i = 0; i < places.size(); ++i) {
        auto& folded = body.points[i].normal;
        folded = SurfaceNormals::fold(SurfaceNormals::unfold(folded) + new_normals[i] - old_normals[i]);
    }
    return body;
}

}  // namespace vw::client
