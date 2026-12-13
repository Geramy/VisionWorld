#pragma once

#include <VWPhysics/World/PhysicsWorld.hpp>

#include <bit>
#include <cmath>
#include <cstdint>
#include <span>

namespace vw::physics::test {

inline constexpr MaterialId kWood{1};
inline constexpr MaterialId kRubber{2};
inline constexpr MaterialId kGrass{3};
inline constexpr ShapeId kUnitBall{1};
inline constexpr ShapeId kUnitBox{2};
inline constexpr ShapeId kUnitCapsule{3};
inline constexpr KindId kBall{1};
inline constexpr KindId kBox{2};
inline constexpr KindId kCapsule{3};
inline constexpr KindId kHand{4};

/// Some place that is no pole, no equator and no side of a patch.
inline const globe::Vector kUp = globe::Vector{0.36, 0.48, 0.8};

class BallGravity : public IGravity<BallGravity> {
public:
    static constexpr PartId kId{10};

private:
    friend class IGravity<BallGravity>;
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector& from_centre) const {
        return globe::Ball::gravity_at(from_centre);
    }
};

/// Level, or waves `height` high with slopes of up to 45 degrees for a height of 4 m.
class Waves : public IGround<Waves> {
public:
    static constexpr PartId kId{20};
    explicit Waves(double height = 0.0) : height_(height) {}

    [[nodiscard]] double height_at(const globe::Vector& direction) const {
        const auto wave = [](double metres) {
            const auto part = metres / 16.0 - std::floor(metres / 16.0);
            return 16.0 * part * part * (1.0 - part) * (1.0 - part);
        };
        const auto at = direction * globe::Ball::kRadiusMetres;
        return height_ * 0.5 * (wave(at.x) + wave(at.y));
    }

private:
    friend class IGround<Waves>;
    [[nodiscard]] bool do_heights(const GroundWindow& window, std::span<float> heights) const {
        for (std::uint32_t row = 0; row < GroundWindow::kPoints; ++row) {
            for (std::uint32_t column = 0; column < GroundWindow::kPoints; ++column) {
                const auto direction =
                    window.piece.direction_at(window.column + column, window.row + row);
                heights[std::size_t{row} * GroundWindow::kPoints + column] =
                    static_cast<float>(height_at(direction));
            }
        }
        return true;
    }

    double height_;
};

[[nodiscard]] inline Catalogue catalogue() {
    Catalogue all;
    static_cast<void>(all.add(kWood, Material{.friction = 0.6F, .density = 600.0F}));
    static_cast<void>(all.add(kRubber, Material{.friction = 0.9F, .bounce = 0.7F,
                                                .density = 100.0F}));
    static_cast<void>(all.add(kGrass, Material{.friction = 0.6F, .rolling = 0.1F}));
    static_cast<void>(all.add(kUnitBall, Shape::ball(0.5F)));
    static_cast<void>(all.add(kUnitBox, Shape::box({0.5F, 0.5F, 0.5F})));
    static_cast<void>(all.add(kUnitCapsule, Shape::capsule(0.5F, 0.3F)));
    static_cast<void>(all.add(kBall, BodyKind{.shape = kUnitBall, .material = kRubber}));
    static_cast<void>(all.add(kBox, BodyKind{.shape = kUnitBox, .material = kWood}));
    static_cast<void>(all.add(kCapsule, BodyKind{.shape = kUnitCapsule, .material = kWood}));
    static_cast<void>(all.add(kHand, BodyKind{.shape = kUnitBall, .material = kWood,
                                              .motion = Motion::Led,
                                              .scale = {0.2F, 0.2F, 0.2F}}));
    return all;
}

constexpr int kASecond = Settings::kStepsPerSecond;

/// East and north of kUp, to place things with.
struct Field {
    globe::Vector up = kUp.normalized();
    globe::Vector east = globe::Vector{0.0, 1.0, 0.0}.cross(up).normalized();
    globe::Vector north = up.cross(east);

    [[nodiscard]] globe::Place at(double metres_east, double metres_north, double height) const {
        return globe::Place::above(up, height).moved(east * metres_east + north * metres_north,
                                                     0.0);
    }
    /// Straight beside and above a place, for what is built on level ground.
    [[nodiscard]] globe::Place beside(double metres_east, double metres_north,
                                      double height) const {
        return globe::Place::at(up * (globe::Ball::kRadiusMetres + height) + east * metres_east +
                                north * metres_north);
    }
    /// Upright, with the sides towards east and north.
    [[nodiscard]] Turn turn() const {
        return Turn::upright(Real3::from(up), Real3::from(east));
    }
};

template <typename... Extra>
[[nodiscard]] auto world_with(const Waves& waves, const Settings& settings, unsigned threads,
                              Extra... extra) {
    return PhysicsWorld{catalogue(), settings,  Crew{ProcessorBackEnd{threads}},
                        BallGravity{}, waves, std::move(extra)...};
}

/// One number for where everything is and how it moves, to the last bit.
class Fingerprint {
public:
    template <typename World>
    [[nodiscard]] static std::uint64_t of(const World& world, std::uint32_t bodies) {
        Fingerprint print;
        for (std::uint32_t i = 0; i < bodies; ++i) {
            if (const auto view = world.look_at(BodyId{i})) {
                print.take(*view);
            }
        }
        return print.sum_;
    }

    void take(const BodyView& view) {
        mix(static_cast<std::uint64_t>(view.card.body));
        mix(static_cast<std::uint64_t>(view.place.x));
        mix(static_cast<std::uint64_t>(view.place.y));
        mix(static_cast<std::uint64_t>(view.place.z));
        for (const auto value : {view.turn.x, view.turn.y, view.turn.z, view.turn.w, view.speed.x,
                                 view.speed.y, view.speed.z, view.spin.x, view.spin.y,
                                 view.spin.z}) {
            mix(std::bit_cast<std::uint32_t>(value + 0.0F));
        }
    }
    [[nodiscard]] std::uint64_t sum() const { return sum_; }

private:
    void mix(std::uint64_t value) {
        constexpr std::uint64_t kPrime = 0x100'0000'01B3;
        sum_ = (sum_ ^ value) * kPrime;
        sum_ ^= sum_ >> 29U;
    }

    std::uint64_t sum_ = 0xCBF2'9CE4'8422'2325;
};

/// Boxes, balls and capsules in the air over a square, all a little turned.
template <typename World>
void drop(World& world, std::uint32_t count, double height, std::uint32_t first = 0) {
    const Field field;
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto k = first + i;
        const auto east = 1.3 * static_cast<double>(i % 8) + 0.1 * static_cast<double>(i % 3);
        const auto north = 1.3 * static_cast<double>(i / 8 % 8) + 0.07 * static_cast<double>(i % 5);
        const auto up = height + 1.4 * static_cast<double>(i / 64);
        const auto turn = field.turn().turned_by(
            {0.1F * static_cast<float>(i % 7), 0.2F * static_cast<float>(i % 4), 0.05F});
        static_cast<void>(world.put({.card = {BodyId{k}, KindId{static_cast<std::uint16_t>(
                                                             1 + k % 3)}},
                                     .made = {},
                                     .place = field.at(east, north, up),
                                     .turn = turn,
                                     .speed = {},
                                     .spin = {}}));
    }
}

}  // namespace vw::physics::test
