#include <VWPhysics/Contacts/Nearest.hpp>

namespace vw::physics {

bool Nearest::take(const Real3& on_shape, const Real3& on_line, const Real3& way) {
    const auto difference = on_shape - on_line;
    if (count_ > 0) {
        // Nothing lies noticeably nearer than what is known.
        constexpr float kNearEnough = 1.0e-4F;
        const auto squared = way.dot(way);
        if (squared - way.dot(difference) <= kNearEnough * squared) {
            return false;
        }
        for (std::size_t i = 0; i < count_; ++i) {
            if (corners_[i].difference == difference) {
                return false;
            }
        }
    }
    const auto before = *this;
    corners_[count_++] = {difference, on_shape, on_line, 1.0F};
    shrink();
    if (is_inside_) {
        return true;
    }
    const auto squared = nearest_.dot(nearest_);
    if (squared >= best_) {
        *this = before;
        return false;
    }
    best_ = squared;
    return true;
}

void Nearest::shrink() {
    if (count_ == 1) {
        corners_[0].part = 1.0F;
        settle();
    } else if (count_ == 2) {
        keep_line(0, 1);
        settle();
    } else if (count_ == 3) {
        std::array<float, 3> parts{};
        static_cast<void>(try_triangle(0, 1, 2, parts));
        for (std::size_t i = 0; i < 3; ++i) {
            corners_[i].part = parts[i];
        }
        settle();
    } else {
        shrink_tetrahedron();
    }
}

void Nearest::keep_line(std::size_t a, std::size_t b) {
    const auto way = corners_[b].difference - corners_[a].difference;
    const auto squared = way.dot(way);
    const auto part =
        squared > 0.0F ? between(-corners_[a].difference.dot(way) / squared, 0.0F, 1.0F) : 0.0F;
    corners_[a].part = 1.0F - part;
    corners_[b].part = part;
}

/// The squared distance from nothing to a triangle, and how much each corner counts in the
/// nearest point. After Ericson, Real-Time Collision Detection, 5.1.5.
float Nearest::try_triangle(std::size_t a, std::size_t b, std::size_t c,
                            std::array<float, 3>& parts) const {
    const auto& pa = corners_[a].difference;
    const auto& pb = corners_[b].difference;
    const auto& pc = corners_[c].difference;
    const auto ab = pb - pa;
    const auto ac = pc - pa;
    const auto d1 = -ab.dot(pa);
    const auto d2 = -ac.dot(pa);
    const auto d3 = -ab.dot(pb);
    const auto d4 = -ac.dot(pb);
    const auto d5 = -ab.dot(pc);
    const auto d6 = -ac.dot(pc);
    const auto va = d3 * d6 - d5 * d4;
    const auto vb = d5 * d2 - d1 * d6;
    const auto vc = d1 * d4 - d3 * d2;
    if (d1 <= 0.0F && d2 <= 0.0F) {
        parts = {1.0F, 0.0F, 0.0F};
    } else if (d3 >= 0.0F && d4 <= d3) {
        parts = {0.0F, 1.0F, 0.0F};
    } else if (vc <= 0.0F && d1 >= 0.0F && d3 <= 0.0F) {
        const auto v = d1 / (d1 - d3);
        parts = {1.0F - v, v, 0.0F};
    } else if (d6 >= 0.0F && d5 <= d6) {
        parts = {0.0F, 0.0F, 1.0F};
    } else if (vb <= 0.0F && d2 >= 0.0F && d6 <= 0.0F) {
        const auto w = d2 / (d2 - d6);
        parts = {1.0F - w, 0.0F, w};
    } else if (va <= 0.0F && d4 - d3 >= 0.0F && d5 - d6 >= 0.0F) {
        const auto w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        parts = {0.0F, 1.0F - w, w};
    } else {
        const auto whole = 1.0F / (va + vb + vc);
        parts = {va * whole, vb * whole, vc * whole};
    }
    const auto nearest = pa * parts[0] + pb * parts[1] + pc * parts[2];
    return nearest.dot(nearest);
}

void Nearest::shrink_tetrahedron() {
    constexpr std::array<std::array<std::size_t, 4>, 4> kSides{
        {{0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 3, 1}, {1, 2, 3, 0}}};
    float least = 3.0e38F;
    std::array<float, 3> best{};
    std::size_t best_side = 4;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto& [a, b, c, opposite] = kSides[i];
        const auto& pa = corners_[a].difference;
        const auto normal =
            (corners_[b].difference - pa).cross(corners_[c].difference - pa);
        const auto inside = normal.dot(corners_[opposite].difference - pa);
        const auto here = -normal.dot(pa);
        // Nothing lies on the same side of this triangle as the fourth corner.
        if (inside * here > 0.0F) {
            continue;
        }
        std::array<float, 3> parts{};
        const auto squared = try_triangle(a, b, c, parts);
        if (squared < least) {
            least = squared;
            best = parts;
            best_side = i;
        }
    }
    if (best_side == 4) {
        is_inside_ = true;
        return;
    }
    const auto& [a, b, c, opposite] = kSides[best_side];
    const std::array<Corner, 3> kept{corners_[a], corners_[b], corners_[c]};
    for (std::size_t i = 0; i < 3; ++i) {
        corners_[i] = kept[i];
        corners_[i].part = best[i];
    }
    count_ = 3;
    settle();
}

void Nearest::settle() {
    std::size_t kept = 0;
    nearest_ = {};
    for (std::size_t i = 0; i < count_; ++i) {
        if (corners_[i].part > 0.0F) {
            corners_[kept] = corners_[i];
            nearest_ += corners_[kept].difference * corners_[kept].part;
            ++kept;
        }
    }
    count_ = kept;
}

Nearest::Result Nearest::result() const {
    Result result;
    for (std::size_t i = 0; i < count_; ++i) {
        result.on_shape += corners_[i].on_shape * corners_[i].part;
        result.on_line += corners_[i].on_line * corners_[i].part;
    }
    result.metres = nearest_.length();
    return result;
}

}  // namespace vw::physics
