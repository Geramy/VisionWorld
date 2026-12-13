#pragma once

// What two things that touch do to each other: ContactBatch of the engine for one touch, without
// lanes. Levers and spins are worked out again in each pass, as that is cheaper than to read them.
using Four = float __attribute__((ext_vector_type(4)));
using Words = unsigned __attribute__((ext_vector_type(4)));

constexpr unsigned kHeads = 4;
constexpr unsigned kIsLoose = 8;
constexpr unsigned kFreeA = 16;
constexpr unsigned kFreeB = 32;
constexpr unsigned kRolls = 64;

struct Range {
  unsigned first;
  unsigned count;
  unsigned unused[2];
};
struct Soft {
  float push;
  float keep;
  float forget;
  float unused;
};
/// Of one pass: [0] pushes apart what overlaps, [1] only holds.
struct Pass {
  Soft loose;
  Soft firm;
  float per_second;
  float seconds;
  float slowest;
  unsigned parts;
};

[[loom::inline]] static Real3 three(Four v) { return Real3{v.x, v.y, v.z}; }
[[loom::inline]] static Four four(Real3 v, float w) { return Four{v.x, v.y, v.z, w}; }

/// Two things in one pass. Everything goes by value: what is passed by address ends up in slow
/// memory.
struct Two {
  Real3 straight_a, round_a, straight_b, round_b;
};
struct Ease {
  Symmetric3 a, b;
  float light_a, light_b;
};
[[loom::inline]] static Symmetric3 ease_of(Four one, Four two) {
  return Symmetric3{one.x, one.y, one.z, one.w, two.x, two.y};
}
[[loom::inline]] static Two two_of(Words link, const Four* speeds) {
  return Two{three(speeds[link.x * 2]), three(speeds[link.x * 2 + 1]), three(speeds[link.y * 2]),
             three(speeds[link.y * 2 + 1])};
}
[[loom::inline]] static Ease eases_of(Words link, const Four* eases) {
  const Four a = eases[link.x * 2 + 1], b = eases[link.y * 2 + 1];
  return Ease{ease_of(eases[link.x * 2], a), ease_of(eases[link.y * 2], b), a.z, b.z};
}
[[loom::inline]] static void put_two(Two two, Words link, Four* speeds) {
  if ((link.z & kFreeA) != 0) {
    speeds[link.x * 2] = four(two.straight_a, 0.0F);
    speeds[link.x * 2 + 1] = four(two.round_a, 0.0F);
  }
  if ((link.z & kFreeB) != 0) {
    speeds[link.y * 2] = four(two.straight_b, 0.0F);
    speeds[link.y * 2 + 1] = four(two.round_b, 0.0F);
  }
}
[[loom::inline]] static float along(Real3 a, Real3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
[[loom::inline]] static Real3 crossed(Real3 a, Real3 b) {
  return Real3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
[[loom::inline]] static Real3 less(Real3 a, Real3 b) {
  return Real3{a.x - b.x, a.y - b.y, a.z - b.z};
}
[[loom::inline]] static Real3 more(Real3 a, Real3 b) {
  return Real3{a.x + b.x, a.y + b.y, a.z + b.z};
}
[[loom::inline]] static Real3 times(Real3 a, float f) { return Real3{a.x * f, a.y * f, a.z * f}; }
[[loom::inline]] static Real3 eased(Symmetric3 e, Real3 v) {
  return Real3{e.xx * v.x + e.xy * v.y + e.xz * v.z, e.xy * v.x + e.yy * v.y + e.yz * v.z,
               e.xz * v.x + e.yz * v.y + e.zz * v.z};
}
[[loom::inline]] static float between_two(Two two, Real3 way, Real3 lever_a, Real3 lever_b) {
  return along(way, less(two.straight_b, two.straight_a)) + along(lever_b, two.round_b) -
         along(lever_a, two.round_a);
}
/// Turns the two by `a` and `b`, each times the impulse.
[[loom::inline]] static Two spun(Two two, Real3 a, Real3 b, float impulse) {
  return Two{two.straight_a, less(two.round_a, times(a, impulse)), two.straight_b,
             more(two.round_b, times(b, impulse))};
}
[[loom::inline]] static Two press(Two two, Ease ease, Real3 way, Real3 lever_a, Real3 lever_b,
                                  float impulse) {
  return Two{less(two.straight_a, times(way, impulse * ease.light_a)),
             less(two.round_a, times(eased(ease.a, lever_a), impulse)),
             more(two.straight_b, times(way, impulse * ease.light_b)),
             more(two.round_b, times(eased(ease.b, lever_b), impulse))};
}
[[loom::inline]] static float larger(float a, float b) { return a > b ? a : b; }
[[loom::inline]] static float smaller(float a, float b) { return a < b ? a : b; }
[[loom::inline]] static Real3 middle_of(const Four* points, unsigned me, unsigned count) {
  const Real3 one = three(points[me * 4]);
  Real3 middle{0.0F + one.x, 0.0F + one.y, 0.0F + one.z};
  if (count > 1) {
    middle = more(middle, three(points[me * 4 + 1]));
  }
  if (count > 2) {
    middle = more(middle, three(points[me * 4 + 2]));
  }
  if (count > 3) {
    middle = more(middle, three(points[me * 4 + 3]));
  }
  const float part = count == 1 ? 1.0F : count == 2 ? 0.5F : count == 3 ? 1.0F / 3.0F : 0.25F;
  return times(middle, part);
}
// The engine's across(), written so that nothing is multiplied with itself through a reference.
[[loom::inline]] static float length_of(Real3 v) {
  return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}
[[loom::inline]] static Real3 across_from(Real3 normal) {
  const bool is_steep = normal.x * normal.x > 0.5F;
  const Real3 side{is_steep ? -normal.y : 0.0F, is_steep ? normal.x : -normal.z,
                   is_steep ? 0.0F : normal.y};
  return times(side, 1.0F / length_of(side));
}
