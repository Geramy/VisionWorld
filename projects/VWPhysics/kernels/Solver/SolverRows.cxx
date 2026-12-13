#include "Solver.hxx"
[[loom::inline]] static float one_over(float value) { return value > 0.0F ? 1.0F / value : 0.0F; }
[[loom::inline]] static float meeting_speed(float apart, float gain, float gap) {
  const bool stays = gap <= 0.0F || apart >= 0.0F || gain >= 0.0F;
  const float met = -std::sqrt(stays ? 0.0F : apart * apart - 2.0F * gain * gap);
  return stays ? apart : met;
}
[[loom::inline]] static float ease_along(Ease ease, Real3 lever_a, Real3 lever_b) {
  return ease.light_a + ease.light_b + along(lever_a, eased(ease.a, lever_a)) +
         along(lever_b, eased(ease.b, lever_b));
}
[[loom::inline]] static float apart_at(Two two, Real3 normal, Real3 arm_a, Real3 arm_b, float gain,
                                       float gap) {
  return meeting_speed(
      along(normal, less(less(more(two.straight_b, crossed(two.round_b, arm_b)), two.straight_a),
                         crossed(two.round_a, arm_a))),
      gain, gap);
}
struct Point {
  float mass;
  float apart;
};
[[loom::inline]] static Point point_at(Two two, Ease ease, Real3 normal, Real3 offset, Four point,
                                       float closing) {
  const Real3 arm_a = three(point), arm_b = less(arm_a, offset);
  return Point{one_over(ease_along(ease, crossed(arm_a, normal), crossed(arm_b, normal))),
               apart_at(two, normal, arm_a, arm_b, closing, point.w)};
}
constexpr unsigned kManifold = 12;
constexpr unsigned kPoints = 4;
// Everything about a touch that stays the same during a step. A manifold is read as twelve times
// four numbers.
VW_KERNEL void SolverRows(VW_ONLY const Range* range, VW_ONLY const Touch* touches,
                          VW_ONLY const Four* manifolds, VW_ONLY const Four* speeds,
                          VW_ONLY const Four* eases, VW_ONLY const Four* gains,
                          VW_ONLY Words* links, VW_ONLY Four* heads, VW_ONLY Four* points,
                          VW_ONLY Four* masses, VW_ONLY Four* pressed, VW_ONLY Four* rubbed,
                          VW_ONLY Four* aparts, VW_ONLY Four* strongest, VW_ONLY Four* rolled) {
  const unsigned me = VW_LANE;
  if (me < range->count) {
    const Touch touch = touches[me];
    const Four* from = manifolds + touch.manifold * kManifold;
    const Four f0 = from[0], f1 = from[1], f2 = from[2], f3 = from[3];
    const unsigned count = __builtin_bit_cast(unsigned, f0.w);
    const float rolling = f3.y;
    const Words link{touch.a, touch.b,
                     count + (touch.is_a_free ? kFreeA : 0) + (touch.is_b_free ? kFreeB : 0) +
                         (touch.is_a_free && touch.is_b_free ? kIsLoose : 0) +
                         (rolling > 0.0F ? kRolls : 0),
                     __builtin_bit_cast(unsigned, rolling)};
    links[me] = link;
    const Two two = two_of(link, speeds);
    const Ease ease = eases_of(link, eases);
    const Real3 normal = three(f0), offset = three(f1);
    const float closing = along(normal, less(three(gains[touch.b * 2]), three(gains[touch.a * 2])));
    const Four p0 = from[kPoints], q0 = from[kPoints + 1];
    const Four none{0.0F, 0.0F, 0.0F, 0.0F};
    const Four p1 = count > 1 ? from[kPoints + 2] : none, q1 = count > 1 ? from[kPoints + 3] : none;
    const Four p2 = count > 2 ? from[kPoints + 4] : none, q2 = count > 2 ? from[kPoints + 5] : none;
    const Four p3 = count > 3 ? from[kPoints + 6] : none, q3 = count > 3 ? from[kPoints + 7] : none;
    points[me * 4] = p0;
    points[me * 4 + 1] = p1;
    points[me * 4 + 2] = p2;
    points[me * 4 + 3] = p3;
    const Point one = point_at(two, ease, normal, offset, p0, closing),
                second_one = point_at(two, ease, normal, offset, p1, closing);
    const Point third = point_at(two, ease, normal, offset, p2, closing),
                fourth = point_at(two, ease, normal, offset, p3, closing);
    const bool has_1 = count > 1, has_2 = count > 2, has_3 = count > 3;
    Real3 middle{0.0F + p0.x, 0.0F + p0.y, 0.0F + p0.z};
    if (has_1) {
      middle = more(middle, three(p1));
    }
    if (has_2) {
      middle = more(middle, three(p2));
    }
    if (has_3) {
      middle = more(middle, three(p3));
    }
    middle = times(middle, 1.0F / static_cast<float>(count));
    float arm = 0.0F + length_of(less(three(p0), middle));
    if (has_1) {
      arm += length_of(less(three(p1), middle));
    }
    if (has_2) {
      arm += length_of(less(three(p2), middle));
    }
    if (has_3) {
      arm += length_of(less(three(p3), middle));
    }
    const Real3 first = across_from(normal);
    const Real3 second = crossed(normal, first);
    const Real3 middle_b = less(middle, offset);
    const Real3 lever_xa = crossed(middle, first), lever_xb = crossed(middle_b, first);
    const Real3 lever_ya = crossed(middle, second), lever_yb = crossed(middle_b, second);
    const float xx = ease_along(ease, lever_xa, lever_xb);
    const float yy = ease_along(ease, lever_ya, lever_yb);
    const float xy =
        along(lever_xa, eased(ease.a, lever_ya)) + along(lever_xb, eased(ease.b, lever_yb));
    const float spread = one_over(xx * yy - xy * xy);
    const Real3 dragged = three(f2);
    const float roll_mass =
        one_over(ease.a.xx + ease.a.yy + ease.a.zz + ease.b.xx + ease.b.yy + ease.b.zz) * 2.0F;
    heads[me * kHeads] = four(normal, f1.w);
    heads[me * kHeads + 1] = four(offset, arm / static_cast<float>(count));
    heads[me * kHeads + 2] = four(first, one_over(along(normal, eased(ease.a, normal)) +
                                                  along(normal, eased(ease.b, normal))));
    heads[me * kHeads + 3] = Four{yy * spread, -xy * spread, xx * spread, roll_mass};
    masses[me] = Four{one.mass, has_1 ? second_one.mass : 0.0F, has_2 ? third.mass : 0.0F,
                      has_3 ? fourth.mass : 0.0F};
    pressed[me] = Four{q0.x, q1.x, q2.x, q3.x};
    aparts[me * 2] = Four{one.apart, has_1 ? second_one.apart : 0.0F, has_2 ? third.apart : 0.0F,
                          has_3 ? fourth.apart : 0.0F};
    aparts[me * 2 + 1] = Four{f3.x, 0.0F, 0.0F, 0.0F};
    rubbed[me] = Four{along(dragged, first), along(dragged, second), f2.w, 0.0F};
    strongest[me] = none;
    rolled[me] = none;
  }
}
