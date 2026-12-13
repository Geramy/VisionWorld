#pragma once

// What each kind of pass does with one touch, the one at `me`.
#include "Solve.hxx"

[[loom::inline]] static Two push_one(Two two, Ease ease, Real3 normal, Real3 offset, Four point,
                                     float pressed) {
  const Real3 arm = three(point);
  return press(two, ease, normal, crossed(arm, normal), crossed(less(arm, offset), normal),
               pressed);
}

/// Starts with what was needed in the small step before.
[[loom::inline]] static void start_touch(const Words* links, const Four* heads, const Four* points,
                                         const Four* pressed, const Four* rubbed,
                                         const Four* rolled, const Four* eases, Four* speeds,
                                         unsigned me) {
  const Words link = links[me];
  const unsigned count = link.z & 7;
  Two two = two_of(link, speeds);
  const Ease ease = eases_of(link, eases);
  const Real3 normal = three(heads[me * kHeads]), offset = three(heads[me * kHeads + 1]),
              first = three(heads[me * kHeads + 2]);
  const Four push = pressed[me];
  two = push_one(two, ease, normal, offset, points[me * 4], push.x);
  if (count > 1) {
    two = push_one(two, ease, normal, offset, points[me * 4 + 1], push.y);
  }
  if (count > 2) {
    two = push_one(two, ease, normal, offset, points[me * 4 + 2], push.z);
  }
  if (count > 3) {
    two = push_one(two, ease, normal, offset, points[me * 4 + 3], push.w);
  }
  const Real3 second = crossed(normal, first), middle = middle_of(points, me, count),
              middle_b = less(middle, offset);
  const Four rub = rubbed[me];
  two = press(two, ease, first, crossed(middle, first), crossed(middle_b, first), rub.x);
  two = press(two, ease, second, crossed(middle, second), crossed(middle_b, second), rub.y);
  two = spun(two, eased(ease.a, normal), eased(ease.b, normal), rub.z);
  if ((link.z & kRolls) != 0) {
    const Real3 roll = three(rolled[me]);
    two.round_a = less(two.round_a, eased(ease.a, roll));
    two.round_b = more(two.round_b, eased(ease.b, roll));
  }
  put_two(two, link, speeds);
}
struct Solved {
  Two two;
  float pressed;
};
[[loom::inline]] static Solved solve_one(Two two, Ease ease, Two gone, Real3 normal, Real3 offset,
                                         Four point, float mass, float before, Soft soft,
                                         float per_second) {
  const Real3 arm = three(point);
  const Real3 lever_a = crossed(arm, normal), lever_b = crossed(less(arm, offset), normal);
  const float gap = point.w + between_two(gone, normal, lever_a, lever_b);
  const bool is_apart = gap > 0.0F;
  const float bias = is_apart ? gap * per_second : larger(gap * soft.push, -3.0F);
  const float kept = is_apart ? 1.0F : soft.keep;
  const float forgotten = is_apart ? 0.0F : soft.forget;
  const float speed = between_two(two, normal, lever_a, lever_b);
  const float wanted = before - mass * kept * (speed + bias) - forgotten * before;
  const float now = larger(wanted, 0.0F);
  return Solved{press(two, ease, normal, lever_a, lever_b, now - before), now};
}

/// Friction along the surface, about the normal and against rolling, then every point.
[[loom::inline]] static void solve_touch(const Pass* pass, const Words* links, const Four* heads,
                                         const Four* points, const Four* masses, Four* pressed,
                                         Four* rubbed, Four* strongest, Four* rolled,
                                         const Four* eases, const Four* ways, Four* speeds,
                                         unsigned me) {
  const Words link = links[me];
  const unsigned count = link.z & 7;
  Two two = two_of(link, speeds);
  const Ease ease = eases_of(link, eases);
  const Four h0 = heads[me * kHeads], h1 = heads[me * kHeads + 1], h2 = heads[me * kHeads + 2],
             h3 = heads[me * kHeads + 3];
  const Real3 normal = three(h0), offset = three(h1), first = three(h2);
  Four push = pressed[me];
  const float all = 0.0F + push.x + push.y + push.z + push.w;
  const float most = h0.w * all;
  if ((link.z & kRolls) != 0) {
    const float most_roll = __builtin_bit_cast(float, link.w) * all;
    const Real3 before = three(rolled[me]);
    const Real3 wanted = less(before, times(less(two.round_b, two.round_a), h3.w));
    const float size = length_of(wanted);
    const float shrink = size > most_roll ? most_roll / (size + 1.0e-20F) : 1.0F;
    const Real3 now = times(wanted, shrink);
    const Real3 change = less(now, before);
    two.round_a = less(two.round_a, eased(ease.a, change));
    two.round_b = more(two.round_b, eased(ease.b, change));
    rolled[me] = four(now, 0.0F);
  }
  const Four rub = rubbed[me];
  const float most_twist = most * h1.w;
  const float wanted_twist = rub.z - along(normal, less(two.round_b, two.round_a)) * h2.w;
  const float twisted = larger(-most_twist, smaller(wanted_twist, most_twist));
  two = spun(two, eased(ease.a, normal), eased(ease.b, normal), twisted - rub.z);

  const Real3 second = crossed(normal, first), middle = middle_of(points, me, count),
              middle_b = less(middle, offset);
  const Real3 lever_xa = crossed(middle, first), lever_xb = crossed(middle_b, first);
  const Real3 lever_ya = crossed(middle, second), lever_yb = crossed(middle_b, second);
  const float speed_x = between_two(two, first, lever_xa, lever_xb);
  const float speed_y = between_two(two, second, lever_ya, lever_yb);
  const float wanted_x = rub.x - (h3.x * speed_x + h3.y * speed_y);
  const float wanted_y = rub.y - (h3.y * speed_x + h3.z * speed_y);
  const float size = std::sqrt(wanted_x * wanted_x + wanted_y * wanted_y);
  const float shrink = size > most ? most / (size + 1.0e-20F) : 1.0F;
  const float now_x = wanted_x * shrink, now_y = wanted_y * shrink;
  two = press(two, ease, first, lever_xa, lever_xb, now_x - rub.x);
  two = press(two, ease, second, lever_ya, lever_yb, now_y - rub.y);
  rubbed[me] = Four{now_x, now_y, twisted, 0.0F};

  const Two gone = two_of(link, ways);
  const Soft soft = (link.z & kIsLoose) != 0 ? pass->loose : pass->firm;
  const float per_second = pass->per_second;
  const Four mass = masses[me];
  Solved one =
      solve_one(two, ease, gone, normal, offset, points[me * 4], mass.x, push.x, soft, per_second);
  push.x = one.pressed;
  if (count > 1) {
    one = solve_one(one.two, ease, gone, normal, offset, points[me * 4 + 1], mass.y, push.y, soft,
                    per_second);
    push.y = one.pressed;
  }
  if (count > 2) {
    one = solve_one(one.two, ease, gone, normal, offset, points[me * 4 + 2], mass.z, push.z, soft,
                    per_second);
    push.z = one.pressed;
  }
  if (count > 3) {
    one = solve_one(one.two, ease, gone, normal, offset, points[me * 4 + 3], mass.w, push.w, soft,
                    per_second);
    push.w = one.pressed;
  }
  pressed[me] = push;
  const Four most_so_far = strongest[me];
  strongest[me] = Four{larger(most_so_far.x, push.x), larger(most_so_far.y, push.y),
                       larger(most_so_far.z, push.z), larger(most_so_far.w, push.w)};
  put_two(one.two, link, speeds);
}
[[loom::inline]] static Solved bounce_one(Two two, Ease ease, Real3 normal, Real3 offset,
                                          Four point, float mass, float before, float strongest,
                                          float apart, float bounce, float slowest) {
  const Real3 arm = three(point);
  const Real3 lever_a = crossed(arm, normal), lever_b = crossed(less(arm, offset), normal);
  const bool has_met = apart < -slowest && strongest > 0.0F && bounce > 0.0F;
  const float wanted =
      before - mass * (between_two(two, normal, lever_a, lever_b) + bounce * apart);
  const float now = has_met ? larger(wanted, 0.0F) : before;
  return Solved{press(two, ease, normal, lever_a, lever_b, now - before), now};
}

[[loom::inline]] static void bounce_touch(const Pass* pass, const Words* links, const Four* heads,
                                          const Four* points, const Four* masses, Four* pressed,
                                          const Four* strongest, const Four* aparts,
                                          const Four* eases, Four* speeds, unsigned me) {
  const Words link = links[me];
  const unsigned count = link.z & 7;
  const Two two = two_of(link, speeds);
  const Ease ease = eases_of(link, eases);
  const Real3 normal = three(heads[me * kHeads]), offset = three(heads[me * kHeads + 1]);
  const Four mass = masses[me], most = strongest[me], apart = aparts[me * 2];
  const float bounce = aparts[me * 2 + 1].x, slowest = pass->slowest;
  Four push = pressed[me];
  Solved one = bounce_one(two, ease, normal, offset, points[me * 4], mass.x, push.x, most.x,
                          apart.x, bounce, slowest);
  push.x = one.pressed;
  if (count > 1) {
    one = bounce_one(one.two, ease, normal, offset, points[me * 4 + 1], mass.y, push.y, most.y,
                     apart.y, bounce, slowest);
    push.y = one.pressed;
  }
  if (count > 2) {
    one = bounce_one(one.two, ease, normal, offset, points[me * 4 + 2], mass.z, push.z, most.z,
                     apart.z, bounce, slowest);
    push.z = one.pressed;
  }
  if (count > 3) {
    one = bounce_one(one.two, ease, normal, offset, points[me * 4 + 3], mass.w, push.w, most.w,
                     apart.w, bounce, slowest);
    push.w = one.pressed;
  }
  pressed[me] = push;
  put_two(one.two, link, speeds);
}
