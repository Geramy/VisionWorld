#include <VWPhysics/Contacts/FaceClip.hpp>

namespace vw::physics {
namespace {

/// Out of the face, across its side from corner `i` to the next.
[[nodiscard]] Real3 outwards(const Face& face, std::size_t i) {
    const auto next = i + 1 < face.count ? i + 1 : 0;
    return (face.corners[next] - face.corners[i]).cross(face.normal);
}

/// Points where two edges cross are told apart by both.
[[nodiscard]] constexpr std::uint32_t crossing(std::uint32_t mark, std::size_t side, bool leaves) {
    return (((mark & 0x3FU) + 1U) << 8U) | (static_cast<std::uint32_t>(side + 1) << 4U) |
           (leaves ? 0x8U : 0x4U);
}

/// Sutherland and Hodgman: what is left of `shape` inside one side of the face.
void cut(const Face& face, std::size_t side, const Face& shape, Face& left) {
    const auto out = outwards(face, side);
    left.count = 0;
    auto add = [&left](const Real3& corner, std::uint32_t mark) {
        if (left.count < Face::kMostCorners) {
            left.corners[left.count] = corner;
            left.marks[left.count++] = mark;
        }
    };
    auto before = shape.count - 1;
    auto outside_before = out.dot(shape.corners[before] - face.corners[side]);
    for (std::size_t i = 0; i < shape.count; ++i) {
        const auto outside = out.dot(shape.corners[i] - face.corners[side]);
        if ((outside > 0.0F) != (outside_before > 0.0F)) {
            const auto part = outside_before / (outside_before - outside);
            const auto way = shape.corners[i] - shape.corners[before];
            add(shape.corners[before] + way * part,
                crossing(shape.marks[before], side, outside > 0.0F));
        }
        if (outside <= 0.0F) {
            add(shape.corners[i], shape.marks[i]);
        }
        before = i;
        outside_before = outside;
    }
}

}  // namespace

void FaceClip::add_points(const Face& face, const Face& other, float margin,
                          const Marks& marks, PointPile& points) {
    std::array<Face, 2> work;
    const Face* now = &other;
    for (std::size_t side = 0; side < face.count && now->count > 0; ++side) {
        auto& left = work[side & 1U];
        cut(face, side, *now, left);
        now = &left;
    }
    for (std::size_t i = 0; i < now->count; ++i) {
        const auto gap = face.normal.dot(now->corners[i] - face.corners[0]);
        if (gap <= margin) {
            const bool is_corner = now->marks[i] < 0x100U;
            points.add(now->corners[i] - face.normal * (0.5F * gap), gap,
                       now->marks[i] + (is_corner ? marks.corners : marks.crossings));
        }
    }
}

void FaceClip::add_points(const Face& face, const Segment& line, float radius, float margin,
                          const Marks& marks, PointPile& points) {
    float first = 0.0F;
    float last = 1.0F;
    for (std::size_t side = 0; side < face.count; ++side) {
        const auto out = outwards(face, side);
        const auto from = out.dot(line.from - face.corners[side]);
        const auto to = out.dot(line.to - face.corners[side]);
        if (from > 0.0F && to > 0.0F) {
            return;
        }
        if (from > 0.0F) {
            const auto part = from / (from - to);
            first = part > first ? part : first;
        } else if (to > 0.0F) {
            const auto part = from / (from - to);
            last = part < last ? part : last;
        }
    }
    if (first > last) {
        return;
    }
    const auto way = line.to - line.from;
    const bool is_point = way.dot(way) < 1.0e-10F;
    for (std::uint32_t end = 0; end < (is_point ? 1U : 2U); ++end) {
        const bool is_end = end == 0 ? first <= 0.0F : last >= 1.0F;
        const auto place = line.at(end == 0 ? first : last);
        const auto height = face.normal.dot(place - face.corners[0]);
        const auto gap = height - radius;
        if (gap <= margin) {
            points.add(place - face.normal * (radius + 0.5F * gap), gap,
                       is_end ? marks.corners + end : marks.crossings + 0x100U + end);
        }
    }
}

}  // namespace vw::physics
