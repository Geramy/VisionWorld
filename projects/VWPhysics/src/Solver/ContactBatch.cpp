#include <VWPhysics/Solver/ContactBatch.hpp>
#include <VWPhysics/Solver/OneTouch.hpp>

namespace vw::physics {
namespace {

struct TwoMasses {
    const BodyMass& a;
    const BodyMass& b;
};

/// Fills in one lane. Returns how easily the two give way there.
float put_row(ContactRow& row, std::size_t lane, const Real3& way, const Real3& arm_a,
              const Real3& arm_b, const TwoMasses& masses) {
    const auto lever_a = arm_a.cross(way);
    const auto lever_b = arm_b.cross(way);
    const auto spin_a = masses.a.ease.apply(lever_a);
    const auto spin_b = masses.b.ease.apply(lever_b);
    row.way.set(lane, way);
    row.lever_a.set(lane, lever_a);
    row.lever_b.set(lane, lever_b);
    row.spin_a.set(lane, spin_a);
    row.spin_b.set(lane, spin_b);
    return masses.a.lightness + masses.b.lightness + lever_a.dot(spin_a) + lever_b.dot(spin_b);
}

[[nodiscard]] float slack(const ContactRow& first, const ContactRow& second, std::size_t lane) {
    const auto mixed = first.lever_a.dot(second.spin_a) + first.lever_b.dot(second.spin_b);
    return mixed[lane];
}

void put_ease(Lanes3 (&rows)[3], std::size_t lane, const Symmetric3& ease) {
    rows[0].set(lane, {ease.xx, ease.xy, ease.xz});
    rows[1].set(lane, {ease.xy, ease.yy, ease.yz});
    rows[2].set(lane, {ease.xz, ease.yz, ease.zz});
}

[[nodiscard]] Lanes3 turned(const Lanes3 (&rows)[3], const Lanes3& v) {
    return {rows[0].dot(v), rows[1].dot(v), rows[2].dot(v)};
}

}  // namespace

void ContactBatch::put(std::size_t lane, const Touch& touch, const Manifold& manifold,
                       const BodyMotion* motions, const BodyMass* masses) {
    const TwoMasses both{masses[touch.a], masses[touch.b]};
    const auto& a = motions[touch.a];
    const auto& b = motions[touch.b];
    a_[lane] = touch.a;
    b_[lane] = touch.b;
    free_a_ |= (touch.is_a_free ? 1U : 0U) << lane;
    free_b_ |= (touch.is_b_free ? 1U : 0U) << lane;
    is_loose_[lane] = touch.is_a_free && touch.is_b_free ? -1 : 0;
    point_count_ = manifold.count > point_count_ ? manifold.count : point_count_;
    lightness_a_[lane] = both.a.lightness;
    lightness_b_[lane] = both.b.lightness;
    friction_[lane] = manifold.friction;
    bounce_[lane] = manifold.bounce;

    const auto& normal = manifold.normal;
    Real3 middle;
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        const auto& from = manifold.points[i];
        auto& point = points_[i];
        const auto arm_b = from.arm - manifold.offset;
        point.mass[lane] = inverse(put_row(point.row, lane, normal, from.arm, arm_b, both));
        point.gap[lane] = from.gap;
        point.pressed[lane] = from.pressed;
        point.apart[lane] = speed_when_they_meet(
            normal.dot(b.speed + b.spin.cross(arm_b) - a.speed - a.spin.cross(from.arm)),
            normal.dot(both.b.speed_gain - both.a.speed_gain), from.gap);
        middle += from.arm;
    }
    middle = middle * (1.0F / static_cast<float>(manifold.count));
    float arm = 0.0F;
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        arm += (manifold.points[i].arm - middle).length();
    }
    twist_arm_[lane] = arm / static_cast<float>(manifold.count);

    const auto first = across(normal);
    const auto second = normal.cross(first);
    const auto middle_b = middle - manifold.offset;
    const auto xx = put_row(slides_[0], lane, first, middle, middle_b, both);
    const auto yy = put_row(slides_[1], lane, second, middle, middle_b, both);
    const auto xy = slack(slides_[0], slides_[1], lane);
    const auto spread = inverse(xx * yy - xy * xy);
    slide_mass_xx_[lane] = yy * spread;
    slide_mass_xy_[lane] = -xy * spread;
    slide_mass_yy_[lane] = xx * spread;
    slid_[0][lane] = manifold.dragged.dot(first);
    slid_[1][lane] = manifold.dragged.dot(second);

    const auto twist_a = both.a.ease.apply(normal);
    const auto twist_b = both.b.ease.apply(normal);
    normal_.set(lane, normal);
    twist_a_.set(lane, twist_a);
    twist_b_.set(lane, twist_b);
    twist_mass_[lane] = inverse(normal.dot(twist_a) + normal.dot(twist_b));
    twisted_[lane] = manifold.twisted;

    if (manifold.rolling > 0.0F) {
        has_rolling_ = true;
        rolling_[lane] = manifold.rolling;
        const auto& ea = both.a.ease;
        const auto& eb = both.b.ease;
        roll_mass_[lane] = inverse(ea.xx + ea.yy + ea.zz + eb.xx + eb.yy + eb.zz) * 2.0F;
        put_ease(ease_a_, lane, ea);
        put_ease(ease_b_, lane, eb);
    }
}

void ContactBatch::start(BodyMotion* motions) const {
    auto a = LaneMotion::speeds(motions, a_);
    auto b = LaneMotion::speeds(motions, b_);
    for (std::uint32_t i = 0; i < point_count_; ++i) {
        points_[i].row.press(points_[i].pressed, lightness_a_, lightness_b_, a, b);
    }
    slides_[0].press(slid_[0], lightness_a_, lightness_b_, a, b);
    slides_[1].press(slid_[1], lightness_a_, lightness_b_, a, b);
    a.round = a.round - twist_a_ * twisted_;
    b.round = b.round + twist_b_ * twisted_;
    if (has_rolling_) {
        a.round = a.round - turned(ease_a_, rolled_);
        b.round = b.round + turned(ease_b_, rolled_);
    }
    a.put_speeds(motions, a_, free_a_);
    b.put_speeds(motions, b_, free_b_);
}

/// Friction: along the surface, about the normal, and against rolling.
void ContactBatch::rub(LaneMotion& a, LaneMotion& b) {
    Lanes pressed{};
    for (std::uint32_t i = 0; i < point_count_; ++i) {
        pressed = pressed + points_[i].pressed;
    }
    const auto most = friction_ * pressed;
    const auto one = all(1.0F);

    if (has_rolling_) {
        const auto most_roll = rolling_ * pressed;
        const auto before = rolled_;
        const auto wanted = before - (b.round - a.round) * roll_mass_;
        const auto size = square_root(wanted.dot(wanted));
        const auto shrink = pick(size > most_roll, most_roll / (size + all(1.0e-20F)), one);
        rolled_ = wanted * shrink;
        const auto change = rolled_ - before;
        a.round = a.round - turned(ease_a_, change);
        b.round = b.round + turned(ease_b_, change);
    }

    const auto most_twist = most * twist_arm_;
    const auto twist_before = twisted_;
    const auto wanted_twist = twist_before - normal_.dot(b.round - a.round) * twist_mass_;
    twisted_ = larger(-most_twist, smaller(wanted_twist, most_twist));
    a.round = a.round - twist_a_ * (twisted_ - twist_before);
    b.round = b.round + twist_b_ * (twisted_ - twist_before);

    const auto speed_x = slides_[0].between(a, b);
    const auto speed_y = slides_[1].between(a, b);
    const auto before_x = slid_[0];
    const auto before_y = slid_[1];
    const auto wanted_x = before_x - (slide_mass_xx_ * speed_x + slide_mass_xy_ * speed_y);
    const auto wanted_y = before_y - (slide_mass_xy_ * speed_x + slide_mass_yy_ * speed_y);
    const auto size = square_root(wanted_x * wanted_x + wanted_y * wanted_y);
    const auto shrink = pick(size > most, most / (size + all(1.0e-20F)), one);
    slid_[0] = wanted_x * shrink;
    slid_[1] = wanted_y * shrink;
    slides_[0].press(slid_[0] - before_x, lightness_a_, lightness_b_, a, b);
    slides_[1].press(slid_[1] - before_y, lightness_a_, lightness_b_, a, b);
}

void ContactBatch::solve(BodyMotion* motions, float per_second, const Softness& loose,
                         const Softness& firm) {
    auto a = LaneMotion::speeds(motions, a_);
    auto b = LaneMotion::speeds(motions, b_);
    const auto way_a = LaneMotion::ways(motions, a_);
    const auto way_b = LaneMotion::ways(motions, b_);
    rub(a, b);

    constexpr float kFastestApart = 3.0F;
    const Lanes nothing{};
    const auto one = all(1.0F);
    const auto push = pick(is_loose_, all(loose.push), all(firm.push));
    const auto keep = pick(is_loose_, all(loose.keep), all(firm.keep));
    const auto forget = pick(is_loose_, all(loose.forget), all(firm.forget));
    for (std::uint32_t i = 0; i < point_count_; ++i) {
        auto& point = points_[i];
        const auto gap = point.gap + point.row.between(way_a, way_b);
        // What is apart still may come as near as it likes, but not through.
        const auto is_apart = gap > nothing;
        const auto bias = pick(is_apart, gap * per_second, larger(gap * push, all(-kFastestApart)));
        const auto kept = pick(is_apart, one, keep);
        const auto forgotten = pick(is_apart, nothing, forget);
        const auto speed = point.row.between(a, b);
        const auto before = point.pressed;
        const auto wanted = before - point.mass * kept * (speed + bias) - forgotten * before;
        point.pressed = larger(wanted, nothing);
        point.strongest = larger(point.strongest, point.pressed);
        point.row.press(point.pressed - before, lightness_a_, lightness_b_, a, b);
    }
    a.put_speeds(motions, a_, free_a_);
    b.put_speeds(motions, b_, free_b_);
}

void ContactBatch::bounce(BodyMotion* motions, float slowest) {
    auto a = LaneMotion::speeds(motions, a_);
    auto b = LaneMotion::speeds(motions, b_);
    const Lanes nothing{};
    for (std::uint32_t i = 0; i < point_count_; ++i) {
        auto& point = points_[i];
        const auto has_met = (point.apart < all(-slowest)) & (point.strongest > nothing) &
                             (bounce_ > nothing);
        const auto speed = point.row.between(a, b);
        const auto before = point.pressed;
        const auto wanted = before - point.mass * (speed + bounce_ * point.apart);
        point.pressed = pick(has_met, larger(wanted, nothing), before);
        point.row.press(point.pressed - before, lightness_a_, lightness_b_, a, b);
    }
    a.put_speeds(motions, a_, free_a_);
    b.put_speeds(motions, b_, free_b_);
}

void ContactBatch::take(std::size_t lane, Manifold& manifold) const {
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        manifold.points[i].pressed = points_[i].pressed[lane] + 0.0F;
        manifold.points[i].strongest = points_[i].strongest[lane] + 0.0F;
        manifold.points[i].apart = points_[i].apart[lane];
    }
    const auto& x = slides_[0].way;
    const auto& y = slides_[1].way;
    const auto dragged = Real3{x.x[lane], x.y[lane], x.z[lane]} * slid_[0][lane] +
                         Real3{y.x[lane], y.y[lane], y.z[lane]} * slid_[1][lane];
    manifold.dragged = dragged.without_minus_zero();
    manifold.twisted = twisted_[lane] + 0.0F;
}

}  // namespace vw::physics
