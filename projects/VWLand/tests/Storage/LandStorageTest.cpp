#include "../Office/OfficeFixture.hpp"

namespace vw::land {
namespace {

using LandStorageTest = OfficeFixture;
using Office = LandOffice<DirectJournal<MemoryLandStore>>;

TEST_F(LandStorageTest, TheWorldSurvivesARestart) {
    const auto city = claim(kAnn, kCities.at(-2, 7));
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    const auto club = found_group(kBob);
    ASSERT_EQ(run(kAnn, &AreaCommands::offer, parcel, Offer{.credits = 9, .buyer = club}),
              std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::give, parcel, kCat, Grant{{Action::Copy}, {}}),
              std::nullopt);
    ASSERT_EQ(run(kAnn, &RegionCommands::found, city, "State"), std::nullopt);
    ASSERT_EQ(run(kAnn, &PeopleCommands::befriend, kBob), std::nullopt);

    const auto stored = store_.load(1);
    ASSERT_TRUE(stored);
    Office again{journal_, *stored, 1};
    const auto& books = again.books();
    EXPECT_EQ(*books.land.areas().find(parcel), *area(parcel));
    EXPECT_EQ(*books.land.cities().find(city), *office_.books().land.cities().find(city));
    EXPECT_EQ(books.land.area_at(kCities.place(-2, 7, {63, 0, 63}))->id, parcel);
    EXPECT_EQ(books.land.area_at(kCities.place(-2, 7, {64.01F, 0, 63}))->id, city);
    EXPECT_EQ(books.land.founded_by(kAnn), 1U);
    EXPECT_EQ(books.access.of(parcel), office_.books().access.of(parcel));
    EXPECT_EQ(books.people.groups().find(club)->members.size(), 1U);
    EXPECT_NE(books.regions.region_of(city), nullptr);

    ASSERT_TRUE(again.run(kBob, kNow, &PeopleCommands::befriend, kAnn));
    ASSERT_TRUE(again.run(kBob, kNow, &AreaCommands::claim, kCities.at(0, 0), "Next"));
    const auto settled = again.settle();
    ASSERT_EQ(settled.size(), 2U);
    EXPECT_TRUE(again.books().people.are_friends(kAnn, kBob)) << "the request was kept";
    EXPECT_GT(settled[1].outcome->land.cities.put.front().id, AreaId{stored->last_id})
        << "ids go on";
}

TEST_F(LandStorageTest, ServersGoOnWithTheirOwnIds) {
    claim(kAnn);
    const auto other = store_.load(2);
    ASSERT_TRUE(other);
    EXPECT_EQ(other->last_id, 0U);
    Office second{journal_, *other, 2};
    ASSERT_TRUE(second.run(kBob, kNow, &AreaCommands::claim, kCities.at(3, 3), "B"));
    const auto id = second.settle().front().outcome->land.cities.put.front().id;
    EXPECT_EQ(IdSource::server_of(static_cast<std::uint64_t>(id)), 2U);
}

TEST_F(LandStorageTest, TheLogSaysWhoDidWhat) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel, kBob), std::nullopt);
    const auto& log = store_.log();
    ASSERT_EQ(log.size(), 3U + 3U);
    EXPECT_EQ(log[3], (LandEvent{kNow, kAnn, Deed::Claimed, static_cast<std::uint64_t>(city)}));
    EXPECT_EQ(log[4], (LandEvent{kNow, kAnn, Deed::Split, static_cast<std::uint64_t>(city)}));
    EXPECT_EQ(log[5],
              (LandEvent{kNow, kAnn, Deed::Transferred, static_cast<std::uint64_t>(parcel)}));
}

}  // namespace
}  // namespace vw::land
