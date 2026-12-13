#include "ThingsFixture.hpp"

#include <limits>
#include <numbers>

namespace vw::land {
namespace {

using PlacingThingsTest = ThingsFixture;

TEST_F(PlacingThingsTest, AnOwnerPutsChangesAndRemovesThings) {
    const auto city = claim(kAnn, kCity);
    const things::ThingForm ball{.shape = things::Shape::Ball, .color = 0xFF'00'00};
    const auto outcome = place(kAnn, at(100, 200), ball);
    ASSERT_TRUE(outcome);
    const auto& put = outcome->things.put.front();
    EXPECT_EQ(put.city, city);
    EXPECT_EQ(put.placed_at, kNow);
    EXPECT_EQ(put.thing.owner, kAnn);
    ASSERT_NE(thing(put.key()), nullptr);
    EXPECT_EQ(thing(put.key())->form, ball);

    const things::ThingPose turned{
        .place = at(300, 5).place,
        .turn = things::ThingTurn::about_up(std::numbers::pi_v<float> / 3.0F)};
    ASSERT_EQ(move(kAnn, put.key(), turned), std::nullopt);
    EXPECT_EQ(thing(put.key())->pose, turned);

    ASSERT_EQ(remove(kAnn, put.key()), std::nullopt);
    EXPECT_EQ(thing(put.key()), nullptr);
    EXPECT_TRUE(store_.sent_home().empty());
    EXPECT_EQ(remove(kAnn, put.key()), Refusal::NoSuchThing);
}

TEST_F(PlacingThingsTest, OnlyWhereOneMayBuild) {
    EXPECT_EQ(objection(place(kAnn, at(5, 5))), Refusal::NotAllowedHere) << "nobody's land";
    const auto city = claim(kAnn, kCity);
    EXPECT_EQ(objection(place(kBob, at(5, 5))), Refusal::NotAllowedHere);
    EXPECT_EQ(objection(place(PersonId{77}, at(5, 5))), Refusal::NoSuchPerson);

    let(kBob, city, {Action::Build});
    const auto id = placed(kBob, at(5, 5));
    let(kBob, city, {});
    ASSERT_NE(thing(id), nullptr) << "what stands there stays";
    EXPECT_EQ(objection(place(kBob, at(8, 5))), Refusal::NotAllowedHere);
    EXPECT_EQ(move(kBob, id, at(8, 5)), Refusal::NotAllowedHere);
    EXPECT_EQ(remove(kBob, id), std::nullopt) << "their own they may always take away";
}

TEST_F(PlacingThingsTest, EveryPieceOfLandUnderItCounts) {
    const auto city = claim(kAnn, kCity);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel, kBob), std::nullopt);

    EXPECT_TRUE(place(kBob, at(63.5F, 30)));
    EXPECT_EQ(objection(place(kBob, at(63.6F, 30))), Refusal::NotAllowedHere);
    EXPECT_EQ(objection(place(kAnn, at(64.4F, 30))), Refusal::NotAllowedHere);
    EXPECT_TRUE(place(kAnn, at(64.5F, 30)));
}

TEST_F(PlacingThingsTest, NotOverTheEdgeNorTooHigh) {
    const auto city = claim(kAnn, kCity);
    EXPECT_EQ(objection(place(kAnn, at(0.4F, 50))), Refusal::OverTheEdge);
    const auto limit = office_.books().land.cities().find(city)->limits.highest_build_metres;
    EXPECT_TRUE(place(kAnn, at(50, 50), {}, limit));
    EXPECT_EQ(objection(place(kAnn, at(50, 50), {}, limit + 0.1F)), Refusal::TooHigh);
}

TEST_F(PlacingThingsTest, NothingWithImpossibleNumbers) {
    claim(kAnn, kCity);
    EXPECT_EQ(objection(place(kAnn, at(50, 50), {.size = {0, 0, 0}})), Refusal::BadThing);
    EXPECT_EQ(objection(place(kAnn, at(50, 50), {.shape = things::Shape{99}})), Refusal::BadThing);
    EXPECT_EQ(objection(place(kAnn, {.turn = {.x = 1, .y = 1, .z = 1, .w = 1}})),
              Refusal::BadThing);
    EXPECT_EQ(objection(place(kAnn, at(50, 50), {}, std::numeric_limits<float>::quiet_NaN())),
              Refusal::BadThing);
}

TEST_F(PlacingThingsTest, OthersMoveButDoNotChange) {
    const auto city = claim(kAnn, kCity);
    const auto id = placed(kAnn, at(50, 50));
    EXPECT_EQ(move(kBob, id, at(60, 50)), Refusal::NotAllowedHere);
    let(kBob, city, {Action::MoveObjects});
    EXPECT_EQ(move(kBob, id, at(60, 50)), std::nullopt);
    EXPECT_EQ(thing(id)->owner, kAnn);

    const things::ThingForm larger{.size = things::ThingSize::cube(2'000)};
    EXPECT_EQ(run(kBob, &ThingCommands::change, id, larger, at(60, 50), 1.0F), Refusal::NotYours);
    EXPECT_EQ(remove(kBob, id), Refusal::NotYours);
}

TEST_F(PlacingThingsTest, ThoseWhoManageTheLandSendThingsHome) {
    const auto city = claim(kAnn, kCity);
    let(kBob, city, {Action::Build});
    let(kCat, city, {Action::Manage});
    const auto first = placed(kBob, at(50, 50));
    const auto second = placed(kBob, at(60, 50));

    EXPECT_EQ(remove(kCat, first), std::nullopt);
    EXPECT_EQ(remove(kAnn, second), std::nullopt);

    ASSERT_EQ(store_.sent_home().size(), 2U);
    EXPECT_EQ(store_.sent_home().front().key(), first);
    EXPECT_EQ(store_.sent_home().front().thing.owner, kBob);
    EXPECT_EQ(store_.log().back(),
              (LandEvent{kNow, kAnn, Deed::ThingSentHome, static_cast<std::uint64_t>(second)}));
}

TEST_F(PlacingThingsTest, APieceOfLandIsFullAtSomePoint) {
    claim(kAnn, kCity);
    for (std::uint32_t i = 0; i < ThingLimits{}.things; ++i) {
        ASSERT_TRUE(place(kAnn, at(10, 10))) << i;
    }
    EXPECT_EQ(objection(place(kAnn, at(31, 31))), Refusal::LandIsFull);
    const auto beside = placed(kAnn, at(33, 10));
    EXPECT_EQ(move(kAnn, beside, at(10, 10)), Refusal::LandIsFull);
    const auto id = office_.books().things.things().everything().put.front().key();
    EXPECT_EQ(move(kAnn, id, at(thing(id)->pose.place.metres().x, 12)), std::nullopt)
        << "what is there already may still be moved about";
}

TEST_F(PlacingThingsTest, FineThingsFillItSooner) {
    const auto city = claim(kAnn, kCity);
    const things::ThingForm ball{.shape = things::Shape::Ball};
    const auto fit = ThingLimits{}.triangles / ball.triangles();
    ThingId last{};
    for (std::uint32_t i = 0; i < fit; ++i) {
        const auto outcome = place(kAnn, at(10, 10), ball);
        ASSERT_TRUE(outcome) << i;
        last = outcome->things.put.front().key();
    }
    EXPECT_EQ(objection(place(kAnn, at(10, 10), ball)), Refusal::LandIsFull);
    EXPECT_TRUE(place(kAnn, at(10, 10)));
    EXPECT_EQ(run(kAnn, &ThingCommands::change, last, things::ThingForm{}, at(10, 10), 1.0F),
              std::nullopt);
    EXPECT_EQ(office_.books().things.cell_at(city, {0, 0}).triangles,
              (fit - 1) * ball.triangles() + 2 * things::ThingForm{}.triangles());
}

}  // namespace
}  // namespace vw::land
