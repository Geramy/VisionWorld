#pragma once

#include <VWPhysics/World/PhysicsWorld.hpp>

#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::playground {

using namespace vw::physics;

inline constexpr KindId kBall{1};
inline constexpr KindId kBox{2};
inline constexpr KindId kCapsule{3};
inline constexpr KindId kPlank{4};
inline constexpr KindId kHeavyBall{5};

class Gravity : public IGravity<Gravity> {
public:
    static constexpr PartId kId{10};

private:
    friend class IGravity<Gravity>;
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector& from_centre) const {
        return globe::Ball::gravity_at(from_centre);
    }
};

/// A level place to build on, with hills around it.
class Meadow : public IGround<Meadow> {
public:
    static constexpr PartId kId{20};
    explicit Meadow(const globe::Vector& middle) : middle_(middle) {}

    [[nodiscard]] double height_at(const globe::Vector& direction) const {
        const auto way = (direction - middle_) * globe::Ball::kRadiusMetres;
        const auto wave = [](double metres) {
            const auto part = metres / 24.0 - std::floor(metres / 24.0);
            return 16.0 * part * part * (1.0 - part) * (1.0 - part);
        };
        constexpr double kLevel = 18.0;
        constexpr double kSlope = 30.0;
        const auto beyond = (way.length() - kLevel) / kSlope;
        const auto part = beyond < 0.0 ? 0.0 : (beyond > 1.0 ? 1.0 : beyond);
        return part * part * (3.0 - 2.0 * part) * 3.0 * (wave(way.x) + wave(way.y));
    }

private:
    friend class IGround<Meadow>;
    [[nodiscard]] bool do_heights(const GroundWindow& window, std::span<float> heights) const {
        for (std::uint32_t row = 0; row < GroundWindow::kPoints; ++row) {
            for (std::uint32_t column = 0; column < GroundWindow::kPoints; ++column) {
                const auto corner =
                    window.piece.direction_at(window.column + column, window.row + row);
                heights[row * GroundWindow::kPoints + column] =
                    static_cast<float>(height_at(corner));
            }
        }
        return true;
    }

    globe::Vector middle_;
};

/// What is tried out: a piece of the planet with things on it.
class Playground {
public:
    using World = PhysicsWorld<Crew<ProcessorBackEnd>, Gravity, Meadow>;

    Playground();

    void build_tower(int boxes);
    void build_pyramid(int rows);
    void build_wall();
    void drop_heap(int things);
    void clear();

    /// `from` and `way` in metres from middle(), in the axes of the planet.
    void throw_ball(const Real3& from, const Real3& speed, bool is_heavy);

    void take(BodyId body);
    /// Where the thing that is held should be. It follows with a limited speed, so that it
    /// can be thrown and does not go through others.
    void hold_at(const Real3& place);
    void let_go() { held_.reset(); }
    [[nodiscard]] std::optional<BodyId> held() const { return held_; }

    void step();
    [[nodiscard]] double step_milliseconds() const { return milliseconds_; }
    [[nodiscard]] std::size_t count() const { return world_.state().memory().table.count(); }
    [[nodiscard]] std::size_t awake() const { return world_.state().memory().awake.size(); }

    struct Seen {
        BodyId body{};
        KindId kind{};
        Real3 place;
        Turn turn;
        bool is_asleep = false;
    };
    [[nodiscard]] std::vector<Seen> look() const;

    [[nodiscard]] const globe::Place& middle() const { return middle_; }
    [[nodiscard]] Real3 up() const { return Real3::from(up_); }
    [[nodiscard]] Real3 east() const { return Real3::from(east_); }
    [[nodiscard]] const Meadow& meadow() const { return meadow_; }

private:
    void put(KindId kind, const globe::Vector& way, const Turn& turn, const Real3& speed = {});

    globe::Vector up_;
    globe::Vector east_;
    globe::Vector north_;
    globe::Place middle_;
    Meadow meadow_;
    World world_;
    std::uint32_t next_ = 0;
    std::uint32_t first_ = 0;
    std::optional<BodyId> held_;
    Real3 wanted_;
    double milliseconds_ = 0.0;
};

}  // namespace vw::playground
