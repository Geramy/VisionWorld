#include <VWClientCore/Body/PersonFile.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <numeric>
#include <string_view>

namespace vw::client {
namespace {

using avatar::Skeleton;
using avatar::Vector3;

static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(PersonFile::Point) == 28 && sizeof(PersonFile::Move) == 8 &&
              sizeof(PersonFile::Level) == 40 && sizeof(PersonFile::Piece) == 100);

constexpr std::string_view kMark = "VWPERSON";
constexpr std::uint32_t kMaxLevels = 8;
constexpr std::uint32_t kMaxPointsOfLevel = 0x10000;
constexpr std::uint32_t kMaxMany = 4'000'000;
constexpr float kMaxMetres = 10.0F;
/// Above 1, as a dark texture may be made lighter.
constexpr float kBrightestDye = 4.0F;
constexpr std::size_t kNameLength = 16;

/// Takes one thing after another and remembers when there was not enough.
class Reader {
public:
    explicit Reader(std::span<const std::byte> bytes) : left_(bytes) {}

    template <typename T>
    T take() {
        T value{};
        take_into(&value, 1);
        return value;
    }
    template <typename T>
    std::vector<T> take_many(std::size_t count) {
        if (count > left_.size() / sizeof(T)) {
            is_good_ = false;
            return {};
        }
        std::vector<T> values(count);
        take_into(values.data(), count);
        return values;
    }
    [[nodiscard]] bool is_finished() const { return is_good_ && left_.empty(); }
    [[nodiscard]] bool is_good() const { return is_good_; }

private:
    template <typename T>
    void take_into(T* target, std::size_t count) {
        const auto size = count * sizeof(T);
        if (size > left_.size()) {
            is_good_ = false;
        } else if (size > 0) {
            std::memcpy(target, left_.data(), size);
            left_ = left_.subspan(size);
        }
    }

    std::span<const std::byte> left_;
    bool is_good_ = true;
};

struct Counts {
    std::uint32_t bones, surfaces, levels, points, starts, moves, indices, pieces;
};
struct SurfaceRecord {
    std::array<char, kNameLength> color, slope;
    float roughness;
    std::uint32_t kind, piece;
};

/// Names become names of files, so nothing but these letters may be in them.
std::optional<std::string> name_of(const std::array<char, kNameLength>& letters) {
    const auto end = std::ranges::find(letters, '\0');
    const bool is_plain = std::all_of(letters.begin(), end, [](char letter) {
        return (letter >= '0' && letter <= '9') || (letter >= 'a' && letter <= 'f');
    });
    return is_plain ? std::optional{std::string{letters.begin(), end}} : std::nullopt;
}

bool is_near(const Vector3& place) {
    return std::abs(place.x) < kMaxMetres && std::abs(place.y) < kMaxMetres &&
           std::abs(place.z) < kMaxMetres;
}

bool is_sound(const PersonFile::Piece& piece) {
    const auto is_share = [](float share) { return share >= 0.0F && share <= kBrightestDye; };
    return piece.dye_count > 0 && piece.dye_count <= piece.dyes.size() &&
           std::ranges::all_of(piece.dyes, [&](const Vector3& dye) {
               return is_share(dye.x) && is_share(dye.y) && is_share(dye.z);
           });
}

bool is_inside(const PersonFile::Range& range, std::size_t count) {
    return range.first <= count && range.count <= count - range.first;
}

}  // namespace

std::optional<std::uint32_t> PersonFile::version_of(std::span<const std::byte> bytes) {
    Reader reader{bytes};
    const auto mark = reader.take<std::array<char, kMark.size()>>();
    const auto version = reader.take<std::uint32_t>();
    const bool is_one = reader.is_good() && std::ranges::equal(mark, kMark);
    return is_one ? std::optional{version} : std::nullopt;
}

std::optional<PersonFile> PersonFile::read(std::span<const std::byte> bytes) {
    Reader reader{bytes};
    const auto mark = reader.take<std::array<char, kMark.size()>>();
    const auto version = reader.take<std::uint32_t>();
    const auto counts = reader.take<Counts>();
    if (!reader.is_good() || !std::ranges::equal(mark, kMark) || version != kVersion ||
        counts.bones != Skeleton::kBones.size() || counts.surfaces > kMaxSurfaces ||
        counts.pieces > kMaxPieces || counts.levels == 0 || counts.levels > kMaxLevels ||
        counts.points > kMaxMany || counts.starts > kMaxMany || counts.moves > kMaxMany ||
        counts.indices > kMaxMany) {
        return std::nullopt;
    }
    PersonFile file;
    file.low_ = reader.take<Vector3>();
    file.size_ = reader.take<Vector3>();
    file.move_size_ = reader.take<float>();
    const auto places = reader.take<BodyShape::Places>();
    file.shape_ = BodyShape{places};
    for (std::uint32_t i = 0; i < counts.surfaces; ++i) {
        const auto record = reader.take<SurfaceRecord>();
        const auto color = name_of(record.color);
        const auto slope = name_of(record.slope);
        const bool is_possible = record.roughness >= 0.0F && record.roughness <= 1.0F;
        if (!color || !slope || !is_possible || record.kind >= kSurfaceKinds ||
            record.piece > counts.pieces) {
            return std::nullopt;
        }
        file.surfaces_.push_back({*color, *slope, record.roughness, record.kind, record.piece});
    }
    file.pieces_ = reader.take_many<Piece>(counts.pieces);
    file.levels_ = reader.take_many<Level>(counts.levels);
    file.points_ = reader.take_many<Point>(counts.points);
    file.starts_ = reader.take_many<std::uint32_t>(counts.starts);
    file.moves_ = reader.take_many<Move>(counts.moves);
    file.indices_ = reader.take_many<std::uint16_t>(counts.indices);
    const bool is_whole = reader.is_finished() && std::ranges::all_of(places, is_near);
    return is_whole && file.is_sound() ? std::optional{std::move(file)} : std::nullopt;
}

bool PersonFile::is_sound() const {
    // Also false for what is not a number.
    const auto is_length = [](float metres) { return metres > 0.0F && metres < kMaxMetres; };
    return is_near(low_) && is_length(size_.x) && is_length(size_.y) && is_length(size_.z) &&
           is_length(move_size_) && shape_.can_walk() &&
           std::ranges::all_of(pieces_, [](const Piece& piece) { return vw::client::is_sound(piece); }) &&
           std::ranges::all_of(points_,
                               [this](const Point& point) {
                                   return point.surface < surfaces_.size() &&
                                          std::ranges::all_of(point.bones,
                                                              [](std::uint8_t bone) {
                                                                  return bone < Skeleton::kBones.size();
                                                              }) &&
                                          std::accumulate(point.weights.begin(), point.weights.end(), 0) == 255;
                               }) &&
           std::ranges::all_of(moves_,
                               [](const Move& move) { return move.shape < Skeleton::kFaceShapes.size(); }) &&
           std::ranges::is_sorted(starts_) && (starts_.empty() || starts_.back() <= moves_.size()) &&
           std::ranges::all_of(levels_, [this](const Level& level) { return is_sound(level); });
}

bool PersonFile::is_sound(const Level& level) const {
    if (!is_inside(level.points, points_.size()) || level.points.count > kMaxPointsOfLevel ||
        level.moved_count > level.points.count ||
        !is_inside({level.first_start, level.moved_count + 1}, starts_.size())) {
        return false;
    }
    return std::ranges::all_of(std::array{level.solid, level.cut, level.soft}, [&](const Range& range) {
        return range.count % 3 == 0 && is_inside(range, indices_.size()) &&
               std::ranges::all_of(std::span{indices_}.subspan(range.first, range.count),
                                   [&](std::uint16_t index) { return index < level.points.count; });
    });
}

}  // namespace vw::client
