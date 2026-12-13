#include <VWPhysics/World/PhysicsWorld.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <span>
#include <vector>

namespace vw::physics {
namespace {

constexpr MaterialId kRubber{5};
constexpr ShapeId kFootballShape{1};
constexpr KindId kFootball{1};
constexpr BodyId kBall{7};

class BallGravity : public IGravity<BallGravity> {
public:
    static constexpr PartId kId{10};

private:
    friend class IGravity<BallGravity>;
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector& from_centre) const {
        return globe::Ball::gravity_at(from_centre);
    }
};

/// Land as the sea left it: level, two metres high.
class LevelGround : public IGround<LevelGround> {
public:
    static constexpr PartId kId{20};

private:
    friend class IGround<LevelGround>;
    [[nodiscard]] bool do_heights(const GroundWindow&, std::span<float> heights) const {
        std::ranges::fill(heights, 2.0F);
        return true;
    }
};

class HitNews : public IListener<HitNews> {
public:
    static constexpr PartId kId{90};
    [[nodiscard]] const std::vector<Hit>& hits() const { return hits_; }

private:
    friend class IListener<HitNews>;
    void do_hear(const Hit& hit) { hits_.push_back(hit); }
    std::vector<Hit> hits_;
};

TEST(RegisteringTest, AGameBringsItsGroundAndABallAndHearsTheHit) {
    Catalogue catalogue;
    ASSERT_EQ(catalogue.add(kRubber, Material{.friction = 1.0F, .bounce = 0.8F, .density = 80.0F}),
              Refusal::None);
    ASSERT_EQ(catalogue.add(kFootballShape, Shape::ball(0.11F)), Refusal::None);
    ASSERT_EQ(catalogue.add(kFootball, BodyKind{.shape = kFootballShape, .material = kRubber}),
              Refusal::None);
    PhysicsWorld world{catalogue, Settings{}, Crew{ProcessorBackEnd{}},
                       BallGravity{}, LevelGround{}, HitNews{}};

    const auto up = globe::Vector{0.36, 0.48, 0.8};
    ASSERT_EQ(world.put({.card = {kBall, kFootball}, .place = globe::Place::above(up, 5.11)}),
              Refusal::None);
    // It falls 3 m, which takes 0.78 s.
    for (int i = 0; i < Settings::kStepsPerSecond; ++i) {
        world.step();
    }

    const auto& hits = world.part<HitNews>().hits();
    ASSERT_FALSE(hits.empty());
    EXPECT_EQ(hits.front().a.body, kBall);
    EXPECT_EQ(hits.front().b.body, kGround);
    EXPECT_NEAR(hits.front().speed, 7.67F, 0.1F);
}

TEST(RegisteringTest, ANumberIsGivenOnceOnly) {
    Catalogue catalogue;
    ASSERT_EQ(catalogue.add(kFootballShape, Shape::ball(0.11F)), Refusal::None);
    EXPECT_EQ(catalogue.add(kFootballShape, Shape::ball(0.2F)), Refusal::NumberTaken);
    EXPECT_EQ(catalogue.add(kFootball, BodyKind{.shape = kFootballShape, .material = kRubber}),
              Refusal::UnknownNumber);
}

}  // namespace
}  // namespace vw::physics
