#include "../Office/OfficeFixture.hpp"

namespace vw::land {
namespace {

/// Loses its connection when told to.
class FailingStore : public ILandStore<FailingStore> {
public:
    void fail() { is_failing_ = true; }

private:
    friend class ILandStore<FailingStore>;

    std::optional<LandChanges> do_load(std::uint16_t) const { return LandChanges{}; }
    bool do_commit(const LandChanges&) { return !is_failing_; }

    bool is_failing_ = false;
};

using LandStorageTest = OfficeFixture;

TEST_F(LandStorageTest, TheWorldSurvivesARestart) {
    const auto city = claim(kAnn, {-2, 7});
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
    LandOffice<MemoryLandStore> again{store_, *stored, 1};
    const auto& books = again.books();
    EXPECT_EQ(*books.land.areas().find(parcel), *area(parcel));
    EXPECT_EQ(*books.land.cities().find(city), *office_.books().land.cities().find(city));
    EXPECT_EQ(books.land.area_at({-2, 7, wire::Vec3{63, 0, 63}})->id, parcel);
    EXPECT_EQ(books.land.area_at({-2, 7, wire::Vec3{64, 0, 63}})->id, city);
    EXPECT_EQ(books.land.founded_by(kAnn), 1U);
    EXPECT_EQ(books.access.of(parcel), office_.books().access.of(parcel));
    EXPECT_EQ(books.people.groups().find(club)->members.size(), 1U);
    EXPECT_NE(books.regions.region_of(city), nullptr);

    EXPECT_TRUE(again.run(kBob, kNow, &PeopleCommands::befriend, kAnn));
    EXPECT_TRUE(again.books().people.are_friends(kAnn, kBob)) << "the request was kept";
    const auto next = again.run(kBob, kNow, &AreaCommands::claim, CityPlace{}, "Next");
    ASSERT_TRUE(next);
    EXPECT_GT(next->land.cities.put.front().id, AreaId{stored->last_id}) << "ids go on";
}

TEST_F(LandStorageTest, ServersGoOnWithTheirOwnIds) {
    claim(kAnn);
    const auto other = store_.load(2);
    ASSERT_TRUE(other);
    EXPECT_EQ(other->last_id, 0U);
    LandOffice<MemoryLandStore> second{store_, *other, 2};
    const auto claimed = second.run(kBob, kNow, &AreaCommands::claim, CityPlace{3, 3}, "B");
    ASSERT_TRUE(claimed);
    EXPECT_EQ(IdSource::server_of(static_cast<std::uint64_t>(claimed->land.cities.put.front().id)),
              2U);
}

TEST_F(LandStorageTest, WhatIsNotStoredDoesNotHappen) {
    FailingStore store;
    LandOffice<FailingStore> office{store, {}, 1};
    ASSERT_TRUE(office.operate(kNow, &OperatorCommands::enrol, kAnn));
    store.fail();
    const auto refused = office.run(kAnn, kNow, &AreaCommands::claim, CityPlace{}, "City");
    ASSERT_FALSE(refused);
    EXPECT_EQ(refused.refusal(), Refusal::NotStored);
    EXPECT_EQ(office.books().land.cities().size(), 0U);
    EXPECT_EQ(office.books().land.founded_by(kAnn), 0U);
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
