#include "ThingsFixture.hpp"

namespace vw::land {
namespace {

/// Ann's city, where everyone may build, with a parcel in its corner.
class ThingsHomeTest : public ThingsFixture {
protected:
    void SetUp() override {
        ThingsFixture::SetUp();
        city_ = claim(kAnn, kCity);
        parcel_ = split(kAnn, city_, TileSet::rectangle({0, 0}, 4, 4));
        for (const auto area : {city_, parcel_}) {
            for (const auto person : {kBob, kCat}) {
                let(person, area, {Action::Build});
            }
        }
    }

    AreaId city_{};
    AreaId parcel_{};
};

TEST_F(ThingsHomeTest, TheOldOwnersThingsGoHome) {
    const auto anns = placed(kAnn, at(10, 10));
    const auto bobs = placed(kBob, at(10, 10));
    const auto cats = placed(kCat, at(10, 10));
    const auto elsewhere = placed(kAnn, at(100, 100));

    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), std::nullopt);

    EXPECT_EQ(thing(anns), nullptr);
    EXPECT_NE(thing(bobs), nullptr);
    EXPECT_NE(thing(cats), nullptr);
    EXPECT_NE(thing(elsewhere), nullptr);
    ASSERT_EQ(store_.sent_home().size(), 1U);
    EXPECT_EQ(store_.sent_home().front().key(), anns);
    EXPECT_EQ(remove(kBob, cats), std::nullopt) << "the new owner decides";
}

TEST_F(ThingsHomeTest, AParcelThatFallsBackKeepsWhatBelongsToOthers) {
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), std::nullopt);
    const auto bobs = placed(kBob, at(10, 10));
    ASSERT_EQ(run(kBob, &AreaCommands::give, parcel_, kCat, Grant{{Action::Build}, {}}),
              std::nullopt);
    const auto cats = placed(kCat, at(12, 10));

    ASSERT_EQ(run(kBob, &AreaCommands::let_go, parcel_), std::nullopt);

    EXPECT_EQ(thing(bobs), nullptr);
    EXPECT_NE(thing(cats), nullptr);
}

TEST_F(ThingsHomeTest, NothingStaysOnLandWithoutOwner) {
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), std::nullopt);
    const auto on_parcel = placed(kBob, at(10, 10));
    placed(kAnn, at(100, 100));
    placed(kCat, at(100, 100));

    ASSERT_EQ(run(kAnn, &AreaCommands::let_go, city_), std::nullopt);
    EXPECT_EQ(office_.books().things.things().size(), 1U);
    EXPECT_NE(thing(on_parcel), nullptr);

    ASSERT_EQ(run(kBob, &AreaCommands::let_go, parcel_), std::nullopt);
    EXPECT_EQ(office_.books().things.things().size(), 0U);
    EXPECT_EQ(store_.sent_home().size(), 3U);
}

TEST_F(ThingsHomeTest, NothingIsKeptOfPeopleWhoAreRemoved) {
    const auto anns = placed(kAnn, at(100, 100));
    const auto cats = placed(kCat, at(10, 10));
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, kBob), std::nullopt);
    const auto bobs = placed(kBob, at(100, 100));

    ASSERT_TRUE(operate(&OperatorCommands::remove, kBob));

    EXPECT_EQ(thing(bobs), nullptr) << "on the land of another";
    EXPECT_NE(thing(anns), nullptr);
    EXPECT_EQ(thing(cats), nullptr) << "the land under it has no owner now";
    ASSERT_EQ(store_.sent_home().size(), 1U);
    EXPECT_EQ(store_.sent_home().front().key(), cats);
}

TEST_F(ThingsHomeTest, TheThingsOfAGroupBelongToItsMembers) {
    const auto club = found_group(kBob);
    const auto bobs = placed(kBob, at(10, 10));
    const auto cats = placed(kCat, at(10, 10));
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel_, club), std::nullopt);
    ASSERT_EQ(run(kBob, &AreaCommands::transfer, parcel_, kAnn), std::nullopt);

    EXPECT_EQ(thing(bobs), nullptr);
    EXPECT_NE(thing(cats), nullptr);
}

TEST_F(ThingsHomeTest, CuttingAndJoiningLandMovesNothing) {
    const auto id = placed(kAnn, at(100, 100));
    const auto piece = split(kAnn, city_, TileSet::rectangle({4, 4}, 4, 4));
    ASSERT_EQ(run(kAnn, &AreaCommands::merge, city_, piece), std::nullopt);

    EXPECT_NE(thing(id), nullptr);
    EXPECT_TRUE(store_.sent_home().empty());
}

TEST_F(ThingsHomeTest, ThingsAreThereAfterARestart) {
    const auto id = placed(kBob, at(100, 100));
    const auto stored = store_.load(1);
    ASSERT_TRUE(stored);

    const LandOffice<DirectJournal<MemoryLandStore>> again{journal_, *stored, 1};

    ASSERT_NE(again.books().things.things().find(id), nullptr);
    EXPECT_EQ(*again.books().things.things().find(id), *office_.books().things.things().find(id));
}

}  // namespace
}  // namespace vw::land
