#include <VWPhysics/Water/Floating.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace vw::physics {
namespace {

constexpr float kGravity = 9.81F;
/// Water that has to move along with a thing, as a part of what the thing pushes aside. It
/// is half for a ball (Lamb, Hydrodynamics, 92).
constexpr float kMovesAlong = 0.5F;
/// Waves that a thing makes take its swing away, for each second.
constexpr float kWaves = 1.0F;

[[nodiscard]] float size(float v) { return std::fabs(v); }

/// How much of a ball is under water that has `part` of its height, and how fast that grows.
[[nodiscard]] float ball_under(float part) { return part * part * (3.0F - 2.0F * part); }
[[nodiscard]] float ball_grows(float part) { return 6.0F * part * (1.0F - part); }

}  // namespace

/// A thing as up to eight parts that are each lifted and held back where they are.
class Floating::Parts {
public:
    explicit Parts(const BodyView& body) {
        const auto& shape = body.shape;
        if (shape.sort == ShapeSort::Ball) {
            count_ = 1;
            high_ = shape.radius;
            const auto side = 3.14159265F * shape.radius * shape.radius;
            sides_ = {side, side, side};
            roughness_ = 0.47F;
            return;
        }
        const auto half = shape.sort == ShapeSort::Capsule
                              ? Real3{shape.radius, shape.half.y + shape.radius, shape.radius}
                              : shape.half;
        const std::array<Real3, 3> axes{body.turn.apply({0.5F * half.x, 0.0F, 0.0F}),
                                        body.turn.apply({0.0F, 0.5F * half.y, 0.0F}),
                                        body.turn.apply({0.0F, 0.0F, 0.5F * half.z})};
        for (std::size_t i = 0; i < kMost; ++i) {
            at_[i] = axes[0] * (i % 2 == 0 ? -1.0F : 1.0F) +
                     axes[1] * (i / 2 % 2 == 0 ? -1.0F : 1.0F) +
                     axes[2] * (i / 4 == 0 ? -1.0F : 1.0F);
        }
        count_ = kMost;
        axes_ = axes;
        // What is not a box fills less of it, and shows less of its sides.
        const auto filled = shape.cubic_metres / (8.0F * half.x * half.y * half.z);
        sides_ = Real3{half.y * half.z, half.x * half.z, half.x * half.y} *
                 (4.0F * filled / static_cast<float>(kMost));
        roughness_ = 1.0F;
    }

    void look(const Real3& up) {
        if (count_ == kMost) {
            high_ = size(axes_[0].dot(up)) + size(axes_[1].dot(up)) + size(axes_[2].dot(up));
        }
    }
    [[nodiscard]] std::size_t count() const { return count_; }
    [[nodiscard]] const Real3& at(std::size_t i) const { return at_[i]; }
    /// How much of a part is under water that is `metres` above its middle.
    [[nodiscard]] float under(float metres) const {
        const auto part = std::clamp((metres + high_) / (2.0F * high_), 0.0F, 1.0F);
        return count_ == 1 ? ball_under(part) : part;
    }
    /// How fast that grows for each metre more. Nothing in the air and deep under water.
    [[nodiscard]] float grows(float metres) const {
        const auto part = std::clamp((metres + high_) / (2.0F * high_), 0.0F, 1.0F);
        const auto each = 1.0F / (2.0F * high_);
        return part <= 0.0F || part >= 1.0F ? 0.0F : (count_ == 1 ? ball_grows(part) : 1.0F) * each;
    }
    /// Half of the area that a part shows to each of its own sides, with how rough it is.
    [[nodiscard]] Real3 drag(const Real3& own_speed) const {
        const auto each = 0.5F * roughness_;
        return {each * sides_.x * size(own_speed.x), each * sides_.y * size(own_speed.y),
                each * sides_.z * size(own_speed.z)};
    }

private:
    static constexpr std::size_t kMost = 8;

    std::array<Real3, kMost> at_{};
    std::array<Real3, 3> axes_{};
    Real3 sides_;
    float roughness_ = 0.0F;
    float high_ = 0.0F;
    std::size_t count_ = 0;
};

/// What the water does to a thing that has some speed at the end of the step.
class Floating::Guess {
public:
    Guess(const BodyView& body, const WaterHere& water, const Parts& parts, const Real3& speed,
          float seconds) {
        const auto back = body.turn.back();
        const auto displaced =
            water.density * body.shape.cubic_metres / static_cast<float>(parts.count());
        for (std::size_t i = 0; i < parts.count(); ++i) {
            const auto& at = parts.at(i);
            const auto there = speed + body.spin.cross(at);
            const auto over = water.metres_over - (at + there * seconds).dot(water.up);
            const auto part = parts.under(over);
            if (part <= 0.0F) {
                continue;
            }
            const auto grows = parts.grows(over);
            under += part * displaced;
            stiff += grows * displaced * kGravity;
            const auto up = water.up * (displaced * part * kGravity);

            const auto through = back.apply(there - water.stream);
            const auto slow = parts.drag(through);
            const auto waves = grows > 0.0F ? kWaves * displaced : 0.0F;
            const Real3 each{part * (water.density * slow.x + waves),
                             part * (water.density * slow.y + waves),
                             part * (water.density * slow.z + waves)};
            most_drag += std::max({each.x, each.y, each.z});
            const auto held =
                body.turn.apply({-each.x * through.x, -each.y * through.y, -each.z * through.z});
            drag += held;
            lift += up;
            torque += at.cross(up + held);
        }
    }

    Real3 lift;
    Real3 drag;
    Real3 torque;
    /// Kilograms of water that it pushes aside.
    float under = 0.0F;
    /// Newton for each metre that it sinks in, and for each metre per second.
    float stiff = 0.0F;
    float most_drag = 0.0F;
};

/// How fast it rises at the end of the step, so that all forces that it has there fit. What is
/// light swings on the water faster than the world steps, and only so never swings by itself.
float Floating::rising(const BodyView& body, const WaterHere& water, const Parts& parts,
                       float seconds) {
    const auto before = body.speed.dot(water.up);
    const auto level = body.speed - water.up * before;
    const auto too_much = [&](float rises) {
        const Guess guess{body, water, parts, level + water.up * rises, seconds};
        const auto all = body.kilograms + kMovesAlong * guess.under;
        return all * (rises - before) / seconds + body.kilograms * kGravity -
               (guess.lift + guess.drag).dot(water.up);
    };
    auto low = std::min(before, 0.0F) - kGravity * seconds;
    auto high = std::max(before, 0.0F) + kGravity * seconds / kMovesAlong;
    auto at_low = too_much(low);
    auto at_high = too_much(high);
    constexpr int kHalves = 8;
    for (int i = 0; i < kHalves; ++i) {
        const auto middle = 0.5F * (low + high);
        const auto here = too_much(middle);
        (here < 0.0F ? low : high) = middle;
        (here < 0.0F ? at_low : at_high) = here;
    }
    return at_high > at_low ? low - at_low * (high - low) / (at_high - at_low) : low;
}

Push Floating::push(const BodyView& body, const WaterHere& water, float step_seconds) {
    const auto falls = kGravity * step_seconds * step_seconds;
    if (body.kilograms <= 0.0F || water.metres_over < -body.shape.reach - falls) {
        return {};
    }
    Parts parts{body};
    parts.look(water.up);
    const auto rises = rising(body, water, parts, step_seconds);
    const auto before = body.speed.dot(water.up);
    const Guess end{body, water, parts, body.speed + water.up * (rises - before), step_seconds};
    if (end.under <= 0.0F) {
        return {};
    }
    // Water that is pushed aside moves too, so light things do not shoot up like a spring.
    const auto all = body.kilograms + kMovesAlong * end.under;
    const auto slowed = 1.0F + step_seconds * end.most_drag / all;
    const auto level = end.drag - water.up * end.drag.dot(water.up);
    const auto climb = (rises - before) / step_seconds + kGravity;
    return {.force = level * (body.kilograms / (all * slowed)) +
                     water.up * (body.kilograms * climb),
            .torque = end.torque * (body.kilograms /
                                    (all * slowed + step_seconds * step_seconds * end.stiff))};
}

}  // namespace vw::physics
