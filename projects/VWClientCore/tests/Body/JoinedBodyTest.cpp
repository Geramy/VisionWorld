#include "PersonBytes.hpp"

#include <VWClientCore/Body/JoinedBody.hpp>

#include <gtest/gtest.h>

#include <numeric>

namespace vw::client {
namespace {

using avatar::Vector3;

Vector3 place_of(const PersonFile::Point& point, const Vector3& low, const Vector3& size) {
    return {low.x + size.x * static_cast<float>(point.place[0]) / 65535.0F,
            low.y + size.y * static_cast<float>(point.place[1]) / 65535.0F,
            low.z + size.z * static_cast<float>(point.place[2]) / 65535.0F};
}

/// One triangle that blends and one that is solid, 1.2 m long, so larger than the room beside 0.
ThingMesh spade() {
    ThingMesh::Level level;
    level.points.resize(3);
    level.points[1].place = {65535, 0, 0};
    level.points[2].place = {0, 65535, 65535};
    level.solid = {0, 1, 2};
    level.soft = {2, 1, 0};
    return {.low = {-0.1F, -0.2F, -0.1F}, .size = {0.2F, 1.2F, 0.2F}, .levels = {level}, .surface_count = 2};
}

class JoinedBodyTest : public testing::Test {
protected:
    PersonFile person_ = *PersonFile::read(PersonBytes{}.bytes());

    [[nodiscard]] JoinedBody join(const std::vector<const ThingMesh*>& things) const {
        return JoinedBody::join(person_, person_.points(), person_.low(), person_.size(), things);
    }
};

TEST_F(JoinedBodyTest, WithoutThingsIsThePerson) {
    const auto joined = join({});
    EXPECT_EQ(joined.indices, person_.indices());
    EXPECT_EQ(joined.points.size(), person_.points().size());
    EXPECT_EQ(joined.levels[0].moved_count, person_.levels()[0].moved_count);
}

TEST_F(JoinedBodyTest, OneRangeHoldsBodyAndThings) {
    const auto thing = spade();
    const auto joined = join({&thing, &thing});
    const auto& level = joined.levels[0];
    EXPECT_EQ(level.points.count, 9U);
    EXPECT_EQ(level.solid.count, 9U);
    EXPECT_EQ(level.cut.count, 0U);
    EXPECT_EQ(level.soft.count, 6U);
    const std::vector<std::uint16_t> solid{joined.indices.begin() + level.solid.first,
                                           joined.indices.begin() + level.solid.first + level.solid.count};
    EXPECT_EQ(solid, (std::vector<std::uint16_t>{0, 1, 2, 3, 4, 5, 6, 7, 8}));
    EXPECT_EQ(joined.indices[level.soft.first], 5);
    // Those that move with the face stay the first ones.
    EXPECT_EQ(level.moved_count, person_.levels()[0].moved_count);
    EXPECT_EQ(level.first_start, person_.levels()[0].first_start);
}

TEST_F(JoinedBodyTest, EachThingHasItsOwnBoneAndSurfaces) {
    const auto thing = spade();
    const auto joined = join({&thing, &thing});
    EXPECT_EQ(joined.points[3].bones[0], BoneFrames::kCount);
    EXPECT_EQ(joined.points[6].bones[0], BoneFrames::kCount + 1);
    EXPECT_EQ(joined.points[6].weights[0], 255);
    EXPECT_EQ(joined.points[3].surface, person_.surfaces().size());
    EXPECT_EQ(joined.points[6].surface, person_.surfaces().size() + 2);
}

TEST_F(JoinedBodyTest, ItsBoneTakesAThingBackToItsRealPlaceAndSize) {
    auto thing = spade();
    const Vector3 low{-0.9F, 0.0F, -0.15F};
    const Vector3 size{1.8F, 1.8F, 0.3F};
    const auto joined = JoinedBody::join(person_, person_.points(), low, size, std::vector<const ThingMesh*>{&thing});
    // Turned by a quarter and moved.
    const BoneFrames::Frame frame{{0, -1, 0, 5, 1, 0, 0, 6, 0, 0, 1, 7}};
    const auto bone = joined.places[0].bone(frame);
    for (std::size_t i = 0; i < 3; ++i) {
        const auto wanted = frame.place_of(place_of(thing.levels[0].points[i], thing.low, thing.size));
        const auto found = bone.place_of(place_of(joined.points[3 + i], low, size));
        EXPECT_LT(body::length(found - wanted), 0.0002F) << i;
    }
}

TEST_F(JoinedBodyTest, LeavesOutWhatHasNoRoom) {
    auto thing = spade();
    const std::vector<const ThingMesh*> many(JoinedBody::kMaxThings + 3, &thing);
    EXPECT_EQ(join(many).places.size(), JoinedBody::kMaxThings);
    thing.levels[0].points.resize(0xFFFF);
    const auto joined = join({&thing});
    EXPECT_EQ(joined.levels[0].points.count, 3U);
    EXPECT_EQ(joined.levels[0].solid.count, 3U);
}

}  // namespace
}  // namespace vw::client
