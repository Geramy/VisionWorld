#include <VWPhysics/Backends/ProcessorBackEnd.hpp>
#include <VWPhysics/Contacts/ShapeTouch.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Queries/ShapeRay.hpp>
#include <VWPhysics/Registry/Catalogue.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWPhysics/Walking/Mover.hpp>
#include <VWPhysics/World/PhysicsWorld.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace vw::physics {
namespace {

/// Appends an axis-aligned box as 12 triangles into `points` and `indices`.
void append_box(std::vector<Real3>& points, std::vector<std::uint32_t>& indices, const Real3& low,
                const Real3& high) {
    const auto base = static_cast<std::uint32_t>(points.size());
    points.push_back({low.x, low.y, low.z});    // 0
    points.push_back({high.x, low.y, low.z});   // 1
    points.push_back({high.x, high.y, low.z});  // 2
    points.push_back({low.x, high.y, low.z});   // 3
    points.push_back({low.x, low.y, high.z});   // 4
    points.push_back({high.x, low.y, high.z});  // 5
    points.push_back({high.x, high.y, high.z}); // 6
    points.push_back({low.x, high.y, high.z});  // 7
    const std::uint32_t faces[12][3] = {
        {0, 2, 1}, {0, 3, 2},  // -Z
        {4, 5, 6}, {4, 6, 7},  // +Z
        {0, 1, 5}, {0, 5, 4},  // -Y
        {3, 7, 6}, {3, 6, 2},  // +Y
        {0, 4, 7}, {0, 7, 3},  // -X
        {1, 2, 6}, {1, 6, 5},  // +X
    };
    for (const auto& f : faces) {
        indices.push_back(base + f[0]);
        indices.push_back(base + f[1]);
        indices.push_back(base + f[2]);
    }
}

/// Hollow cabin (4m x 3m x 4m): floor, roof, back wall (-X), left (-Z), right (+Z), OPEN doorway (+X).
void make_open_cabin(std::vector<Real3>& points, std::vector<std::uint32_t>& indices) {
    append_box(points, indices, {-2.0F, 0.0F, -2.0F}, {2.0F, 0.2F, 2.0F});   // floor
    append_box(points, indices, {-2.0F, 2.8F, -2.0F}, {2.0F, 3.0F, 2.0F});   // roof
    append_box(points, indices, {-2.0F, 0.2F, -2.0F}, {-1.8F, 2.8F, 2.0F});  // back wall (-X)
    append_box(points, indices, {-1.8F, 0.2F, -2.0F}, {2.0F, 2.8F, -1.8F});  // left wall (-Z)
    append_box(points, indices, {-1.8F, 0.2F, 1.8F}, {2.0F, 2.8F, 2.0F});    // right wall (+Z)
}

constexpr MaterialId kMat{1};
constexpr ShapeId kCabinShape{10};
constexpr ShapeId kBallShape{11};
constexpr ShapeId kBoxShape{12};

struct DownGravity : IGravity<DownGravity> {
    static constexpr PartId kId{1};
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector&) const { return {0.0, -9.81, 0.0}; }
};

struct DeepGround : IGround<DeepGround> {
    static constexpr PartId kId{2};
    [[nodiscard]] bool do_heights(const GroundWindow&, std::span<float> heights) const {
        for (auto& h : heights) {
            h = -10.0F;
        }
        return true;
    }
};

TEST(MeshBvhTest, PlayerWalksInsideHollowCabinAndHitsInnerWalls) {
    std::vector<Real3> points;
    std::vector<std::uint32_t> indices;
    make_open_cabin(points, indices);

    Catalogue cat;
    ASSERT_EQ(cat.add(kMat, Material{}), Refusal::None);
    ASSERT_EQ(cat.add_mesh(kCabinShape, points, indices), Refusal::None);
    const auto* header = cat.find_mesh(kCabinShape);
    ASSERT_NE(header, nullptr);
    EXPECT_EQ(header->tri_count, 60U);

    WorldState world{std::move(cat), Settings{}};
    const globe::Place origin = globe::Place::at({0.0, globe::Ball::kRadiusMetres, 0.0});
    const Thing cabin{.card = {.body = BodyId{1}, .kind = KindId{1}},
                      .made = BodyKind{.shape = kCabinShape, .material = kMat,
                                       .motion = Motion::Fixed},
                      .place = moved_on(origin, header->middle),
                      .turn = {}};
    ASSERT_EQ(world.put(cabin), Refusal::None);

    // Player starts outside the +X doorway (x = 3.0, y = 0.2) and walks straight INTO the cabin!
    Mover mover{world, PersonSize{}, {0.0, 1.0, 0.0}};
    globe::Place feet = moved_on(origin, {3.0F, 0.2F, 0.0F});
    const Real3 walked_in = mover.allowed(feet, {-3.0F, 0.0F, 0.0F});
    EXPECT_LT(walked_in.x, -2.5F) << "Player must walk freely into open cabin doorway (not blocked by AABB box)";

    // Inside the cabin at (0, 0.2, 0), floor_at must detect the cabin floor at y = 0.2.
    feet = moved_on(origin, {0.0F, 0.25F, 0.0F});
    const auto floor_h = mover.floor_at(feet, 0.5F);
    ASSERT_TRUE(floor_h.has_value());
    EXPECT_NEAR(*floor_h, -0.05F, 0.02F);

    // Walking into the back wall (-X at x = -1.8) must stop before passing through x = -1.8.
    const Real3 against_wall = mover.allowed(feet, {-3.0F, 0.0F, 0.0F});
    EXPECT_GT(against_wall.x, -1.8F) << "Inner back wall must stop the player";
}

TEST(MeshBvhTest, RayPassesThroughOpenDoorwayAndHitsInnerBackWall) {
    std::vector<Real3> points;
    std::vector<std::uint32_t> indices;
    make_open_cabin(points, indices);

    Catalogue cat;
    ASSERT_EQ(cat.add(kMat, Material{}), Refusal::None);
    ASSERT_EQ(cat.add_mesh(kCabinShape, points, indices), Refusal::None);
    const auto* shape = cat.find(kCabinShape);
    ASSERT_NE(shape, nullptr);

    // Ray from outside (+X = 4.0 relative to cabin center) straight through doorway along -X.
    const Ray ray{{4.0F, 0.0F, 0.0F}, {-10.0F, 0.0F, 0.0F}};
    const auto hit = ShapeRay::cast(*shape, cat.hulls(), {}, ray, cat.meshes());
    ASSERT_TRUE(hit.has_value());
    // Should hit inner face of back wall at x = -1.8 (distance 5.8 m along 10 m ray -> part = 0.58),
    // NOT the outer AABB face at x = +2.0 (part = 0.20)!
    EXPECT_NEAR(hit->part, 0.58F, 0.01F);
    EXPECT_NEAR(hit->normal.x, 1.0F, 0.01F);
}

TEST(MeshBvhTest, DynamicBallAndBoxSettleInsideOpenCabinFloor) {
    std::vector<Real3> points;
    std::vector<std::uint32_t> indices;
    make_open_cabin(points, indices);

    Catalogue cat;
    ASSERT_EQ(cat.add(kMat, Material{}), Refusal::None);
    ASSERT_EQ(cat.add_mesh(kCabinShape, points, indices), Refusal::None);
    ASSERT_EQ(cat.add(kBallShape, Shape::ball(0.2F)), Refusal::None);
    ASSERT_EQ(cat.add(kBoxShape, Shape::box({0.25F, 0.25F, 0.25F})), Refusal::None);
    const auto* header = cat.find_mesh(kCabinShape);
    ASSERT_NE(header, nullptr);

    PhysicsWorld world{std::move(cat), Settings{}, Crew{ProcessorBackEnd{1}}, DownGravity{},
                       DeepGround{}};
    const globe::Place origin = globe::Place::at({0.0, globe::Ball::kRadiusMetres, 0.0});
    ASSERT_EQ(world.put({.card = {.body = BodyId{1}},
                         .made = BodyKind{.shape = kCabinShape, .material = kMat,
                                          .motion = Motion::Fixed},
                         .place = moved_on(origin, header->middle)}),
              Refusal::None);
    // Drop a ball and a box INSIDE the cabin at y = 1.2m (above floor at 0.2m, below roof at 2.8m).
    ASSERT_EQ(world.put({.card = {.body = BodyId{2}},
                         .made = BodyKind{.shape = kBallShape, .material = kMat,
                                          .motion = Motion::Free, .kilograms = 2.0F},
                         .place = moved_on(origin, {-0.5F, 1.2F, 0.0F})}),
              Refusal::None);
    ASSERT_EQ(world.put({.card = {.body = BodyId{3}},
                         .made = BodyKind{.shape = kBoxShape, .material = kMat,
                                          .motion = Motion::Free, .kilograms = 5.0F},
                         .place = moved_on(origin, {0.5F, 1.2F, 0.0F})}),
              Refusal::None);

    for (int i = 0; i < 60; ++i) {
        world.step();
    }
    const auto ball = world.look_at(BodyId{2});
    const auto box = world.look_at(BodyId{3});
    ASSERT_TRUE(ball.has_value());
    ASSERT_TRUE(box.has_value());
    const float ball_y = Real3::from(ball->place - origin).y;
    const float box_y = Real3::from(box->place - origin).y;
    // Floor top is at y = 0.20 m; ball radius 0.20 m -> rests ~0.40 m; box half 0.25 m -> rests ~0.45 m.
    EXPECT_NEAR(ball_y, 0.40F, 0.04F);
    EXPECT_NEAR(box_y, 0.45F, 0.04F);
}

}  // namespace
}  // namespace vw::physics
