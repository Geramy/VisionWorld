#pragma once

#include <VWClientCore/Body/BodyShape.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// One person as tools/avatar/pack_people.py writes them: a .vwperson file. Everything
/// in it is checked, as such files may come from anybody. What is left can be drawn
/// without looking at it again.
class PersonFile {
public:
    /// Since 3 the points of skin carry what skin_marks.py says and no color. Those of 2 are all
    /// white, which means no marks. Since 4 there are the versions of Skeleton::kLevels, and before
    /// there were four. Apps that do not know a number refuse it and do not draw it wrongly.
    static constexpr std::uint32_t kVersion = 4;
    static constexpr std::uint32_t kOldestVersion = 2;
    static constexpr std::size_t kMaxSurfaces = 48;
    static constexpr std::size_t kSurfaceKinds = 4;
    static constexpr std::size_t kMaxPieces = 8;
    /// The face shapes, and after them the joint shapes.
    static constexpr std::size_t kShapes =
        avatar::Skeleton::kFaceShapes.size() + avatar::Skeleton::kJointShapes.size();
    static constexpr std::size_t kMaxDyes = 8;

    /// Empty when the file is damaged or of a version that this app does not know.
    static std::optional<PersonFile> read(std::span<const std::byte> bytes);
    /// Empty when it is no such file at all.
    static std::optional<std::uint32_t> version_of(std::span<const std::byte> bytes);

    /// The layout of VWPersonPoint in PeopleShaderTypes.h.
    struct Point {
        std::array<std::uint16_t, 3> place;
        std::uint16_t surface;
        std::array<std::int16_t, 2> normal;
        std::array<std::uint16_t, 2> uv;
        std::array<std::uint8_t, 4> bones;
        std::array<std::uint8_t, 4> weights;
        std::array<std::uint8_t, 3> tint;
        std::uint8_t shade;
    };
    /// One shape moves one point.
    struct Move {
        std::array<std::int16_t, 3> offset;
        std::uint16_t shape;
    };
    /// What a part of the body is made of. The names are those of texture files without
    /// their ending, and empty where there is none.
    struct Surface {
        std::string color;
        std::string slope;
        float roughness;
        std::uint32_t kind;
        /// The piece of clothing that this belongs to, counted from 1, or 0 for none.
        std::uint32_t piece;
    };
    /// A piece of clothing that comes in several colors: red, green and blue, which its
    /// texture is multiplied by.
    struct Piece {
        std::uint32_t dye_count;
        std::array<avatar::Vector3, kMaxDyes> dyes;
    };
    struct Range {
        std::uint32_t first;
        std::uint32_t count;
    };
    /// The person with as many triangles as some distance needs. Only the first
    /// `moved_count` points move with the face.
    struct Level {
        Range points;
        std::uint32_t first_start;
        std::uint32_t moved_count;
        /// Indices without holes, with holes, and those that blend with what is behind.
        Range solid;
        Range cut;
        Range soft;
    };

    /// Puts the triangles in an order that is drawn faster and looks the same; see TriangleOrder.
    /// Takes some milliseconds.
    void improve_order();
    /// How many points are worked out for each triangle of the finest level.
    [[nodiscard]] float points_per_triangle() const;

    [[nodiscard]] const BodyShape& shape() const { return shape_; }
    /// Places of points go from `low` to `low + size`.
    [[nodiscard]] const avatar::Vector3& low() const { return low_; }
    [[nodiscard]] const avatar::Vector3& size() const { return size_; }
    [[nodiscard]] float move_size() const { return move_size_; }
    [[nodiscard]] const std::vector<Surface>& surfaces() const { return surfaces_; }
    [[nodiscard]] const std::vector<Piece>& pieces() const { return pieces_; }
    /// The finest first.
    [[nodiscard]] const std::vector<Level>& levels() const { return levels_; }
    [[nodiscard]] const std::vector<Point>& points() const { return points_; }
    /// For point i of a level, its moves go from start first_start + i to the next.
    [[nodiscard]] const std::vector<std::uint32_t>& starts() const { return starts_; }
    [[nodiscard]] const std::vector<Move>& moves() const { return moves_; }
    /// Counted from the first point of the level.
    [[nodiscard]] const std::vector<std::uint16_t>& indices() const { return indices_; }

private:
    PersonFile() = default;

    [[nodiscard]] bool is_sound() const;
    [[nodiscard]] bool is_sound(const Level& level) const;

    BodyShape shape_;
    avatar::Vector3 low_;
    avatar::Vector3 size_;
    float move_size_ = 0.0F;
    std::vector<Surface> surfaces_;
    std::vector<Piece> pieces_;
    std::vector<Level> levels_;
    std::vector<Point> points_;
    std::vector<std::uint32_t> starts_;
    std::vector<Move> moves_;
    std::vector<std::uint16_t> indices_;
};

}  // namespace vw::client
