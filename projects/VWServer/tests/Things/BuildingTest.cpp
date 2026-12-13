#include "BuildingTown.hpp"

#include <VWServer/Things/ThingFooting.hpp>

#include <map>

namespace vw::server {
namespace {

using namespace things;

using BuildingTest = BuildingTown;

TEST_F(BuildingTest, EveryoneNearSeesWhatSomeoneBuilds) {
    const auto pose = standing_at(305, 300);
    const auto id = place(kAnn, pose, {.shape = Shape::Cone});
    for (const auto peer : {kAnn, kBob}) {
        ASSERT_NE(seen(peer, id), nullptr);
        EXPECT_EQ(seen(peer, id)->pose, pose);
        EXPECT_EQ(seen(peer, id)->owner, person(kAnn));
    }

    const auto moved = standing_at(500, 310);
    const auto answer = build(kAnn, ChangeThing{id, {.color = 5}, moved});
    EXPECT_FALSE(answer.refusal());
    EXPECT_EQ(answer.made(), 0U);
    ASSERT_NE(seen(kBob, id), nullptr);
    EXPECT_EQ(seen(kBob, id)->form.color, 5U);
    EXPECT_EQ(heard(kBob).things.size(), 1U) << "it left the square where it was";

    EXPECT_FALSE(build(kAnn, RemoveThing{id}).refusal());
    EXPECT_EQ(seen(kBob, id), nullptr);
}

TEST_F(BuildingTest, OnlyNewsTravels) {
    for (int i = 0; i < 40; ++i) {
        place(kAnn, standing_at(290 + static_cast<float>(i % 10), 300));
        now_ += std::chrono::seconds{1};
    }
    step();
    const auto before = transport_.heard[kBob].thing_count;
    place(kAnn, standing_at(305, 300));
    step();
    step();
    EXPECT_EQ(transport_.heard[kBob].thing_count, before + 1);
}

TEST_F(BuildingTest, WhoeverComesSeesWhatIsThereAndForgetsItWhenTheyLeave) {
    const auto id = place(kAnn, standing_at(305, 300));
    ASSERT_TRUE(enter(kCat));
    EXPECT_EQ(seen(kCat, id), nullptr) << "they arrive in another city";
    stand(kCat, ground_at(kCity.x, kCity.z, 600, 300));
    step();
    EXPECT_NE(seen(kCat, id), nullptr);
    stand(kCat, kSpawn);
    step();
    EXPECT_EQ(seen(kCat, id), nullptr);
}

TEST_F(BuildingTest, ManyThingsArriveInParts) {
    auto form = ThingForm{};
    for (int i = 0; i < 1'200; ++i) {
        const auto x = 130.0F + static_cast<float>(i % 40) * 3.0F;
        const auto z = 130.0F + static_cast<float>(i / 40) * 4.0F;
        form.color = static_cast<std::uint32_t>(i);
        place(kAnn, standing_at(x, z), form);
        now_ += std::chrono::seconds{1};
    }
    ASSERT_TRUE(enter(kCat));
    stand(kCat, ground_at(kCity.x, kCity.z, 600, 300));
    for (int i = 0; i < 8; ++i) {
        step();
    }
    std::size_t count = 0;
    for (const auto& [square, things] : heard(kCat).things) {
        count += things.size();
    }
    EXPECT_EQ(count, 1'200U);
}

TEST_F(BuildingTest, TheLandDecidesWhoMayBuild) {
    const PlaceThing wish{.city = kCity, .pose = standing_at(305, 300)};
    EXPECT_EQ(build(kBob, wish).refusal(), land::Refusal::NotAllowedHere);
    const auto* area = desk_->books().land.area_at(ground_at(kCity.x, kCity.z, 1, 1));
    ask(kAnn, land::GiveRight{.area = area->id,
                              .to = person(kBob),
                              .grant = {{land::Action::Build}, {}}});
    EXPECT_FALSE(build(kBob, wish).refusal());
}

TEST_F(BuildingTest, PeopleStandOnWhatWasBuilt) {
    const ThingForm hall{.size = {40'000, 6'000, 40'000}};
    auto pose = standing_at(320, 300);
    pose.place.y += static_cast<std::int32_t>(2.5F * ThingPlace::kStepsPerMetre);
    place(kAnn, pose, hall);
    const auto land = height_of(ground_at(kCity.x, kCity.z, 320, 300));
    const auto stands_at = [&](float x, float above) {
        const wire::WorldPosition feet{kCity.x, kCity.z, wire::Vec3{x, land + above, 300.0F}};
        return ThingFooting::at(desk_->books(), feet, ground_).value_or(-1.0F) - land;
    };
    EXPECT_NEAR(stands_at(301.0F, 6.0F), 6.0F, 0.01F) << "19 m from its middle";
    EXPECT_NEAR(stands_at(301.0F, 8.0F), 6.0F, 0.01F) << "in a jump";
    EXPECT_NEAR(stands_at(301.0F, 0.0F), 0.0F, 0.01F) << "inside";
    const auto beside = height_of(ground_at(kCity.x, kCity.z, 299, 300)) - land;
    EXPECT_NEAR(stands_at(299.0F, 6.0F), beside, 0.01F) << "beside it";
    carry_out(land::HideThings{person(kAnn), true});
    const auto below = height_of(ground_at(kCity.x, kCity.z, 301, 300)) - land;
    EXPECT_NEAR(stands_at(301.0F, 6.0F), below, 0.01F) << "on something hidden";
}

TEST_F(BuildingTest, DiversAreBetweenTheSurfaceAndTheBottom) {
    const auto place = ground_at(kCity.x, kCity.z, 320, 300);
    constexpr auto kBottom = static_cast<std::int32_t>(100.0F * kSeaLevelMetres) - 900;
    ground_.reshape(TerrainChunkId::containing(place),
                    std::vector<std::int32_t>(TerrainChunk::kSampleCount, kBottom));
    const auto footing_at = [&](float above_sea) {
        const wire::WorldPosition feet{kCity.x, kCity.z,
                                       wire::Vec3{320.0F, kSeaLevelMetres + above_sea, 300.0F}};
        return ThingFooting::at(desk_->books(), feet, ground_).value_or(0.0F) - kSeaLevelMetres;
    };
    EXPECT_NEAR(footing_at(1.0F), -kSwimmersDepthMetres, 0.01F);
    EXPECT_NEAR(footing_at(-5.0F), -5.0F, 0.01F);
    EXPECT_NEAR(footing_at(-20.0F), -9.0F, 0.01F) << "nobody sinks into the land";
}

TEST_F(BuildingTest, NotTooHighNorTooFarAway) {
    auto pose = standing_at(305, 300);
    pose.place.y += 490 * 65'536;
    EXPECT_EQ(build(kAnn, PlaceThing{kCity, {}, pose}).refusal(), land::Refusal::TooFarAway);
    stand(kAnn, moved_by(ground_at(kCity.x, kCity.z, 300, 300), {0.0F, 450.0F, 0.0F}));
    EXPECT_FALSE(build(kAnn, PlaceThing{kCity, {}, pose}).refusal());
    pose.place.y += 10 * 65'536;
    EXPECT_EQ(build(kAnn, PlaceThing{kCity, {}, pose}).refusal(), land::Refusal::TooHigh);
}

TEST_F(BuildingTest, NobodyAsksWithoutEnd) {
    std::size_t refused = 0;
    for (std::size_t i = 0; i < rules_.building.requests_in_a_row + 5; ++i) {
        const packets::VWThingRequestPacket packet{1, RemoveThing{ThingId{9}}};
        const auto answer = desk_->build(*sessions_.find(kAnn), packet, ground_, now_);
        ASSERT_TRUE(answer);
        refused += answer->refusal() == land::Refusal::TooOften ? 1 : 0;
    }
    EXPECT_EQ(refused, 5U);
}

TEST_F(BuildingTest, ThingsAreThereAfterARestart) {
    const auto id = place(kAnn, standing_at(305, 300));
    open();
    ASSERT_TRUE(enter(kBob));
    stand(kBob, ground_at(kCity.x, kCity.z, 300, 300));
    step();
    EXPECT_NE(seen(kBob, id), nullptr);
}

TEST_F(BuildingTest, NobodySeesHiddenThingsUntilTheyAreShownAgain) {
    const auto id = place(kAnn, standing_at(305, 300));
    const auto far = place(kAnn, standing_at(500, 310));

    carry_out(land::HideThings{person(kAnn), true});
    for (const auto peer : {kAnn, kBob}) {
        EXPECT_EQ(seen(peer, id), nullptr);
        EXPECT_EQ(seen(peer, far), nullptr);
    }
    ASSERT_TRUE(enter(kCat));
    stand(kCat, ground_at(kCity.x, kCity.z, 400, 300));
    step();
    EXPECT_EQ(seen(kCat, id), nullptr) << "nor does whoever comes later";

    carry_out(land::HideThings{person(kAnn), false});
    for (const auto peer : {kAnn, kBob, kCat}) {
        EXPECT_NE(seen(peer, id), nullptr);
        EXPECT_NE(seen(peer, far), nullptr);
    }
}

TEST_F(BuildingTest, WhoseThingsAreHiddenCanOnlyTakeThemAway) {
    const auto id = place(kAnn, standing_at(305, 300));
    carry_out(land::HideThings{person(kAnn), true});

    const PlaceThing another{.city = kCity, .form = {}, .pose = standing_at(310, 300)};
    EXPECT_EQ(build(kAnn, another).refusal(), land::Refusal::NotAllowedHere);
    EXPECT_EQ(build(kAnn, ChangeThing{id, {.color = 5}, standing_at(305, 300)}).refusal(),
              land::Refusal::NotAllowedHere);
    EXPECT_FALSE(build(kAnn, RemoveThing{id}).refusal());

    carry_out(land::HideThings{person(kAnn), false});
    EXPECT_FALSE(build(kAnn, another).refusal());
}

TEST_F(BuildingTest, OneThingCanBeTakenAway) {
    const auto id = place(kAnn, standing_at(305, 300));
    const auto other = place(kAnn, standing_at(310, 300));
    carry_out(land::TakeThing{id});
    EXPECT_EQ(seen(kBob, id), nullptr);
    EXPECT_NE(seen(kBob, other), nullptr);
    EXPECT_TRUE(desk_->carries_out({.id = 1, .what = land::TakeThing{ThingId{12'345}}}))
        << "there is none";
}

}  // namespace
}  // namespace vw::server
