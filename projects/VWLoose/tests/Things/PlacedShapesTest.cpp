#include <VWLoose/Things/PlacedShapes.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWLoose/World/People.hpp>
#include <VWSchemas/models/ModelFile_generated.h>

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Things/ThingTurn.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <optional>

namespace vw::loose {
namespace {

using physics::Real3;
using things::Shape;

class PlacedShapesTest : public testing::Test {
protected:
    static constexpr float kFrom = 100.0F;

    /// Turned a quarter about the upright axis, so that x is where -z was.
    void put(const things::ThingForm& form, bool is_turned = false) {
        const auto solid = shapes_.solid(world_, form);
        ASSERT_TRUE(solid);
        const auto turn =
            is_turned ? things::ThingTurn::about_up(1.5707963F).rotation() : avatar::Rotation{};
        ASSERT_EQ(world_.put(solid->at({physics::BodyId{0}, PlacedShapes::kBuilt}, middle_,
                                       {turn.x, turn.y, turn.z, turn.w})),
                  physics::Refusal::None);
    }
    /// How far from the middle a ray meets it that comes from outside along `way`.
    [[nodiscard]] std::optional<float> met(const Real3& way, const Real3& aside = {}) const {
        std::optional<float> metres;
        world_.each_near(physics::Bounds::around(middle_, {kFrom, kFrom, kFrom}, {kFrom, kFrom, kFrom}),
                         [&](const physics::Body& body, const physics::Stand& stand) {
                             const auto off = Real3::from(middle_ - stand.place);
                             const physics::Ray ray{off + aside - way * kFrom, way * (2.0F * kFrom)};
                             const auto hit = physics::ShapeRay::cast(
                                 body.shape, world_.hulls(), stand.turn, ray, world_.meshes());
                             metres = hit ? std::optional{kFrom * (1.0F - 2.0F * hit->part)} : std::nullopt;
                         });
        return metres;
    }

    [[nodiscard]] static physics::Catalogue catalogue() {
        physics::Catalogue all;
        PlacedShapes::add_to(all);
        return all;
    }

    globe::Place middle_ = globe::Place::at({40.0, globe::Ball::kRadiusMetres + 3.0, -7.0});
    physics::WorldState world_{catalogue(), physics::Settings{}};
    PlacedShapes shapes_;
};

constexpr Real3 kDown{0.0F, -1.0F, 0.0F};
constexpr Real3 kUp{0.0F, 1.0F, 0.0F};
constexpr Real3 kRight{1.0F, 0.0F, 0.0F};
constexpr Real3 kBack{0.0F, 0.0F, 1.0F};

TEST_F(PlacedShapesTest, ABoxIsAsLargeAsItWasBuilt) {
    put({.shape = Shape::Box, .size = {64'000, 3'000, 200}});
    EXPECT_NEAR(*met(kRight), 32.0F, 0.001F);
    EXPECT_NEAR(*met(kDown), 1.5F, 0.001F);
    EXPECT_NEAR(*met(kBack), 0.1F, 0.001F);
    EXPECT_FALSE(met(kBack, {32.1F, 0.0F, 0.0F}));
}

TEST_F(PlacedShapesTest, ACylinderIsRound) {
    put({.shape = Shape::Cylinder, .size = {4'000, 6'000, 4'000}});
    EXPECT_NEAR(*met(kDown), 3.0F, 0.001F);
    for (int i = 0; i < 48; ++i) {
        const auto angle = 0.131F * static_cast<float>(i);
        EXPECT_NEAR(*met({std::cos(angle), 0.0F, std::sin(angle)}), 2.0F, 0.036F) << i;
    }
}

TEST_F(PlacedShapesTest, AConeStandsOnItsRoundSide) {
    put({.shape = Shape::Cone, .size = {4'000, 6'000, 4'000}});
    EXPECT_NEAR(*met(kDown), 3.0F, 0.001F);
    EXPECT_NEAR(*met(kUp), 3.0F, 0.001F);
    EXPECT_NEAR(*met(kRight), 1.0F, 0.02F) << "half as wide at half its height";
}

TEST_F(PlacedShapesTest, ARampRisesFromItsFrontToItsBack) {
    put({.shape = Shape::Ramp, .size = {2'000, 3'000, 8'000}});
    EXPECT_NEAR(*met(kDown), 0.0F, 0.001F);
    EXPECT_NEAR(*met(kDown, {0.9F, 0.0F, 3.0F}), 1.125F, 0.001F);
    EXPECT_NEAR(*met(kDown, {-0.9F, 0.0F, -3.0F}), -1.125F, 0.001F);
    EXPECT_NEAR(*met(kUp, {0.0F, 0.0F, 3.0F}), 1.5F, 0.001F);
}

TEST_F(PlacedShapesTest, ARampTurnsWithItsCity) {
    put({.shape = Shape::Ramp, .size = {2'000, 3'000, 8'000}}, true);
    // What was at +z is at +x.
    EXPECT_NEAR(*met(kDown, {3.0F, 0.0F, 0.0F}), 1.125F, 0.001F);
    EXPECT_NEAR(*met(kDown, {-3.0F, 0.0F, 0.9F}), -1.125F, 0.001F);
}

TEST_F(PlacedShapesTest, MakesAHullForEachSizeOnce) {
    for (const auto shape : {Shape::Ramp, Shape::Cone, Shape::Ramp, Shape::Ball, Shape::Box}) {
        EXPECT_TRUE(shapes_.solid(world_, {.shape = shape, .size = things::ThingSize::cube(2'000)}));
    }
    EXPECT_EQ(shapes_.hulls(), 2U);
    EXPECT_TRUE(shapes_.solid(world_, {.shape = Shape::Cone, .size = {10, 10, 10}}));
    EXPECT_TRUE(shapes_.solid(
        world_, {.shape = Shape::Cylinder, .size = things::ThingSize::cube(things::ThingSize::kLargest)}));
    EXPECT_EQ(shapes_.hulls(), 4U);
}

TEST_F(PlacedShapesTest, ImportedModelUsesTriangleMeshBvhAndLetsRayThroughOpenDoorway) {
    // Build a minimal flatbuffer ModelFile with a hollow back wall at z = -0.45 (leaving center + front open).
    flatbuffers::FlatBufferBuilder fbb;
    std::vector<wire::ModelPoint> pts;
    const auto mk = [](float x, float y, float z) {
        const auto q = [](float v) {
            return static_cast<std::uint16_t>(std::clamp((v + 0.5F) * 65535.0F, 0.0F, 65535.0F));
        };
        const std::array<std::uint16_t, 3> p{q(x), q(y), q(z)};
        const std::array<std::int16_t, 2> n{0, 0};
        const std::array<std::uint16_t, 2> uv{0, 0};
        return wire::ModelPoint{p, 0, n, uv, 0xFFFFFFFFU};
    };
    // Back wall (z = -0.45) + floor (y = -0.45); front (+z) is completely open.
    pts.push_back(mk(-0.5F, -0.5F, -0.45F));
    pts.push_back(mk(0.5F, -0.5F, -0.45F));
    pts.push_back(mk(0.5F, 0.5F, -0.45F));
    pts.push_back(mk(-0.5F, 0.5F, -0.45F));
    pts.push_back(mk(-0.5F, -0.45F, 0.5F));
    pts.push_back(mk(0.5F, -0.45F, 0.5F));
    const std::vector<std::uint32_t> idx{0, 1, 2, 0, 2, 3, 0, 1, 5, 0, 5, 4};
    const std::vector<wire::ModelGroup> grps{wire::ModelGroup{0, 12, 0, 1}};
    const auto level = wire::CreateModelLevel(fbb, fbb.CreateVectorOfStructs(pts),
                                              fbb.CreateVector(idx), fbb.CreateVectorOfStructs(grps), 1.0F);
    const std::array<float, 3> lo{-0.5F, -0.5F, -0.5F};
    const std::array<float, 3> sz{1.0F, 1.0F, 1.0F};
    const wire::ModelBounds bounds{lo, sz};
    const auto root = wire::CreateModelFile(fbb, &bounds, 0, 0, fbb.CreateVector(&level, 1));
    fbb.Finish(root);
    const ByteView bytes{reinterpret_cast<const std::byte*>(fbb.GetBufferPointer()), fbb.GetSize()};
    const auto hash = Sha256::of(bytes);

    auto bank = std::make_shared<ModelMeshBank>();
    const auto entry = bank->put(hash, bytes);
    ASSERT_NE(entry, nullptr);
    EXPECT_EQ(entry->stats.vertices, 6U);
    EXPECT_EQ(entry->stats.triangles, 4U);
    EXPECT_GE(entry->stats.complexity, 1U);

    shapes_.set_meshes(bank);
    const things::ThingForm form{.shape = Shape::Box,
                                 .size = things::ThingSize::cube(4'000),
                                 .model = things::ModelForm{.file = hash, .bytes = static_cast<std::uint32_t>(bytes.size()), .triangles = 4, .made = things::ThingSize::cube(4'000)}};
    put(form);
    // Ray along -Z from front (+Z) passes through open front wall and hits back wall at z = -1.8 m (not outer box +2.0 m!).
    const auto hit = met({0.0F, 0.0F, -1.0F}, {0.0F, 0.0F, 0.0F});
    ASSERT_TRUE(hit);
    EXPECT_NEAR(*hit, -1.8F, 0.05F);
}

TEST(ThingBodyIdTest, Maps64BitProductionThingIdsWithoutCollidingWithPeople) {
    const auto heli = body_id_of(ThingId{281474976713467ULL});
    ASSERT_TRUE(heli);
    EXPECT_GT(static_cast<std::uint32_t>(*heli), 0U);
    EXPECT_LT(static_cast<std::uint32_t>(*heli), 0x8000'0000U);
    EXPECT_EQ(body_id_of(ThingId{281474976713467ULL}), heli);
    EXPECT_NE(body_id_of(ThingId{281474976713468ULL}), heli);
    EXPECT_FALSE(body_id_of(ThingId{0}).has_value());
}

}  // namespace
}  // namespace vw::loose
