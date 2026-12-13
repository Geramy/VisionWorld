#include "../Support/LandWorld.hpp"

#include <algorithm>

namespace vw::storage {
namespace {

using namespace land;

class PostgresLandStoreTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (!IsSkipped()) {
            make_tables();
        }
    }
};

/// The same records in both, whatever their order.
template <typename Record>
void expect_same(const Shelf<Record>& before, const Shelf<Record>& after) {
    EXPECT_EQ(before.size(), after.size());
    before.for_each([&](const Record& record) {
        const auto* found = after.find(record.key());
        ASSERT_NE(found, nullptr);
        EXPECT_EQ(*found, record);
    });
}

TEST_F(PostgresLandStoreTest, ARestartKeepsEverything) {
    LandWorld world{address(), 0xFFFF};
    world.enrol_everyone();
    DeviceKey device{};
    device.fill(0xAB);
    const PersonKey key{device};
    ASSERT_TRUE(world.operate(&OperatorCommands::replace_key, kAnn, key));
    ASSERT_TRUE(world.operate(&OperatorCommands::admit, Arrival{key, device, "Ann"}));
    ASSERT_TRUE(world.operate(&OperatorCommands::suspend, kCat,
                              std::optional{Term{kNow + std::chrono::hours{1}}}));

    const auto city = world.claim({kAnn, device}, kCities.at(-2, 7));
    EXPECT_EQ(world.books().land.founded_on(device), 1U);
    const auto second = world.claim(kBob, kCities.at(-1, 7));
    ASSERT_NE(city, AreaId{});
    EXPECT_GT(static_cast<std::uint64_t>(city), std::uint64_t{1} << 63U) << "the highest ids fit";
    const auto cut = world.ask(kAnn, &AreaCommands::split, city, TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_TRUE(cut);
    const auto parcel = cut->land.areas.put.back().id;
    const auto founded = world.ask(kBob, &PeopleCommands::found_group, "B\xC3\xBCro \"1\"'; --");
    ASSERT_TRUE(founded);
    const auto group = founded->people.groups.put.front().id;

    ASSERT_TRUE(world.ask(kAnn, &AreaCommands::offer, parcel, Offer{.credits = 9, .buyer = group}));
    ASSERT_TRUE(world.ask(kAnn, &AreaCommands::give, parcel, GroupMembers{group, RoleId::Member},
                          Grant{{Action::Copy}, {kNow + std::chrono::hours{2}}}));
    ASSERT_TRUE(world.ask(kAnn, &AreaCommands::give, parcel, OwnersFriends{},
                          Grant{ActionSet::all(), {}}));
    ASSERT_TRUE(world.ask(kAnn, &AreaCommands::ban, parcel, kCat, Term{}));
    ASSERT_TRUE(world.ask(kBob, &AreaCommands::transfer, second, group));
    ASSERT_TRUE(world.ask(kAnn, &PeopleCommands::befriend, kBob));
    ASSERT_TRUE(world.ask(kBob, &PeopleCommands::befriend, kAnn));
    ASSERT_TRUE(world.ask(kBob, &PeopleCommands::open_to, kAnn, std::optional{Openness::City}));
    ASSERT_TRUE(world.ask(kAnn, &PeopleCommands::open_to_all, Openness::Visits));
    ASSERT_TRUE(world.ask(kAnn, &PeopleCommands::block, kCat, "C'at"));
    ASSERT_TRUE(world.ask(kBob, &PeopleCommands::block, kCat, "Cat"));
    ASSERT_TRUE(world.ask(kBob, &PeopleCommands::unblock, kCat));
    avatar::AvatarLook look;
    ASSERT_TRUE(look.set_person("gita"));
    look.wear(avatar::Skeleton::kSlots.id_at(0), {{}, 0x8D5524});
    ASSERT_TRUE(world.ask(kAnn, &PeopleCommands::wear, look));
    const auto state = world.ask(kAnn, &RegionCommands::found, city, "State");
    ASSERT_TRUE(state);
    ASSERT_TRUE(world.ask(kAnn, &RegionCommands::invite, state->regions.put.front().id,
                          std::vector{second}));

    const LandWorld again{address(), 0xFFFF};
    const auto& before = world.books();
    const auto& after = again.books();
    expect_same(before.land.cities(), after.land.cities());
    expect_same(before.land.areas(), after.land.areas());
    expect_same(before.people.people(), after.people.people());
    expect_same(before.people.identities(), after.people.identities());
    expect_same(before.people.devices(), after.people.devices());
    expect_same(before.people.friendships(), after.people.friendships());
    expect_same(before.people.blocks(), after.people.blocks());
    expect_same(before.people.groups(), after.people.groups());
    expect_same(before.regions.regions(), after.regions.regions());
    for (const auto area : {city, second, parcel}) {
        EXPECT_EQ(before.access.of(area), after.access.of(area));
    }
    EXPECT_EQ(after.people.person_with(key), kAnn);
    EXPECT_EQ(after.people.people().find(kAnn)->look, look);
    EXPECT_EQ(after.people.openness_of(kBob, kAnn), Openness::City);
    EXPECT_EQ(after.people.openness_of(kAnn, kBob), Openness::Visits);
    EXPECT_TRUE(after.people.has_blocked(kAnn, kCat));
    EXPECT_FALSE(after.people.has_blocked(kBob, kCat));
}

TEST_F(PostgresLandStoreTest, WhatIsTakenAwayStaysAway) {
    LandWorld world{address(), 1};
    world.enrol_everyone();
    const auto city = world.claim(kAnn, {});
    const auto split = [&](const TileSet& piece) {
        const auto cut = world.ask(kAnn, &AreaCommands::split, city, piece);
        return cut ? cut->land.areas.put.back().id : AreaId{};
    };
    const auto merged = split(TileSet::rectangle({0, 0}, 4, 4));
    ASSERT_TRUE(world.ask(kAnn, &AreaCommands::merge, city, merged));
    const auto bobs = split(TileSet::rectangle({8, 0}, 4, 4));
    ASSERT_TRUE(world.ask(kAnn, &AreaCommands::transfer, bobs, kBob));
    ASSERT_TRUE(world.ask(kAnn, &PeopleCommands::befriend, kBob));
    ASSERT_TRUE(world.ask(kAnn, &PeopleCommands::found_group, "Short"));
    ASSERT_TRUE(world.ask(kBob, &PeopleCommands::block, kAnn, "Ann"));
    ASSERT_TRUE(world.operate(&OperatorCommands::remove, kAnn));

    LandWorld again{address(), 1};
    EXPECT_EQ(again.books().land.areas().size(), 2U);
    ASSERT_NE(again.books().land.areas().find(city), nullptr);
    EXPECT_EQ(again.books().land.areas().find(city)->owner, std::nullopt);
    EXPECT_TRUE(again.books().land.areas().find(bobs)->is_owned_by(kBob));
    EXPECT_FALSE(again.books().people.exists(kAnn));
    EXPECT_EQ(again.books().people.friendships().size(), 0U);
    EXPECT_EQ(again.books().people.groups().size(), 0U);
    EXPECT_EQ(again.books().people.blocks().size(), 0U);
    EXPECT_NE(again.claim(kBob, kCities.at(1, 0)), AreaId{}) << "and work goes on";
}

TEST_F(PostgresLandStoreTest, AGiftWithoutCopyOutlivesWhoItWaitedFor) {
    LandWorld world{address(), 1};
    world.enrol_everyone();
    // Two from Bob to Ann, of which he still has the second, and one from Ann to Cat.
    Connection{address()}.run("INSERT INTO gifts (gift, giver, receiver, is_moved, is_back) VALUES "
                              "(1, 2, 1, true, false), (2, 2, 1, false, false), "
                              "(3, 1, 3, true, false)");
    ASSERT_TRUE(world.operate(&OperatorCommands::remove, kAnn)) << world.problem();
    EXPECT_EQ(count("SELECT count(*) FROM gifts"), 1);
    EXPECT_EQ(count("SELECT count(*) FROM gifts WHERE gift = 1 AND receiver = 2 AND is_back"), 1);
}

TEST_F(PostgresLandStoreTest, IdsGoOnAfterARestart) {
    AreaId first{};
    {
        LandWorld world{address(), 5};
        world.enrol_everyone();
        first = world.claim(kAnn, {});
    }
    LandWorld again{address(), 5};
    EXPECT_GT(again.claim(kBob, kCities.at(1, 0)), first);
}

TEST_F(PostgresLandStoreTest, TheLogOnlyGrows) {
    LandWorld world{address(), 1};
    world.enrol_everyone();
    world.claim(kAnn, {});
    EXPECT_EQ(count("SELECT count(*) FROM land_log"), 4);
    EXPECT_EQ(count("SELECT count(*) FROM land_log WHERE deed = 1 AND by = 1 AND at = 1000000"), 1);
    Connection connection{address()};
    EXPECT_THROW(connection.run("DELETE FROM land_log"), DatabaseError);
    EXPECT_THROW(connection.run("UPDATE land_log SET by = 2"), DatabaseError);
    EXPECT_THROW(connection.run("TRUNCATE land_log"), DatabaseError);
}

TEST_F(PostgresLandStoreTest, AServerThatWasReplacedCanStoreNothing) {
    LandWorld old{address(), 1};
    old.enrol_everyone();
    LandWorld now{address(), 1};
    EXPECT_EQ(old.claim(kAnn, {}), AreaId{});
    EXPECT_NE(old.problem().find("started with the number 1"), std::string::npos) << old.problem();
    EXPECT_EQ(old.claim(kAnn, {}), AreaId{}) << "also not at the second try";
    EXPECT_NE(now.claim(kAnn, {}), AreaId{});
}

TEST_F(PostgresLandStoreTest, TablesThatAreTooOldAreNotTouched) {
    Connection{address()}.run("DELETE FROM schema_updates");
    std::string problem;
    PostgresLandStore store{address(), [&](const std::string& text) { problem = text; }};
    EXPECT_FALSE(store.load(1));
    EXPECT_NE(problem.find("vw_database update"), std::string::npos) << problem;
}

}  // namespace
}  // namespace vw::storage
