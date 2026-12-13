#include "OfficeFixture.hpp"

namespace vw::land {
namespace {

using VanishedOwnerTest = OfficeFixture;

TEST_F(VanishedOwnerTest, LandStaysFrozenUntilSomeoneClaimsTheCity) {
    const auto city = claim(kAnn);
    const auto anns = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    const auto bobs = split(kAnn, city, TileSet::rectangle({8, 0}, 4, 4));
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, bobs, kBob), std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::give, anns, kCat, Grant{ActionSet::all(), {}}),
              std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::give, anns, Everyone{}, Grant{}), std::nullopt);

    ASSERT_TRUE(operate(&OperatorCommands::remove, kAnn));
    EXPECT_FALSE(area(city)->owner);
    EXPECT_FALSE(may(kCat, Action::Build, anns));
    EXPECT_FALSE(may(kBob, Action::Enter, anns));
    EXPECT_EQ(run(kCat, &AreaCommands::give, anns, kCat, Grant{{Action::Build}, {}}),
              Refusal::NotYours);
    EXPECT_TRUE(may(kBob, Action::Build, bobs));

    ASSERT_EQ(run(kCat, &AreaCommands::claim, kCities.at(0, 0), "Cat's"), std::nullopt);
    EXPECT_TRUE(area(anns)->is_owned_by(kCat));
    EXPECT_TRUE(may(kBob, Action::Enter, anns)) << "old rights are gone";
    EXPECT_TRUE(area(bobs)->is_owned_by(kBob));
}

TEST_F(VanishedOwnerTest, AGroupThatVanishesAlongLeavesItsLandToo) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({0, 0}, 4, 4));
    const auto club = found_group(kAnn);
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, parcel, club), std::nullopt);
    ASSERT_TRUE(operate(&OperatorCommands::remove, kAnn));
    EXPECT_FALSE(office_.books().people.exists(club));
    EXPECT_EQ(office_.books().land.areas().size(), 0U) << "nobody owns any of the city";
    EXPECT_EQ(office_.books().access.lists().size(), 0U);
}

TEST_F(VanishedOwnerTest, LandOfAGroupPassesToItsNextHead) {
    const auto city = claim(kAnn);
    const auto club = found_group(kAnn);
    ASSERT_EQ(run(kAnn, &PeopleCommands::invite, club, kBob), std::nullopt);
    ASSERT_EQ(run(kBob, &PeopleCommands::join, club), std::nullopt);
    ASSERT_EQ(run(kAnn, &AreaCommands::transfer, city, club), std::nullopt);
    ASSERT_TRUE(operate(&OperatorCommands::remove, kAnn));
    EXPECT_TRUE(may(kBob, Action::Manage, city));
}

TEST_F(VanishedOwnerTest, NobodysLandNamesThemAnyMore) {
    const auto open = claim(kBob);
    const auto closed = claim(kCat, kCities.at(1, 0));
    const Grant building{{Action::Build}, {}};
    ASSERT_EQ(run(kBob, &AreaCommands::give, open, kAnn, building), std::nullopt);
    ASSERT_EQ(run(kBob, &AreaCommands::give, open, kCat, building), std::nullopt);
    ASSERT_EQ(run(kCat, &AreaCommands::ban, closed, kAnn, Term{}), std::nullopt);
    ASSERT_EQ(run(kBob, &AreaCommands::offer, open, Offer{.credits = 9, .buyer = kAnn}),
              std::nullopt);

    ASSERT_TRUE(operate(&OperatorCommands::remove, kAnn));
    EXPECT_TRUE(may(kCat, Action::Build, open));
    EXPECT_TRUE(area(open)->is_owned_by(kBob));
    EXPECT_EQ(area(open)->offer, std::nullopt) << "nobody else was meant to buy it";
    office_.books().access.lists().for_each([](const AccessList& list) {
        EXPECT_FALSE(list.grants.contains(kAnn));
        EXPECT_TRUE(list.bans.empty());
    });
}

TEST_F(VanishedOwnerTest, AllTheirCitiesLeaveTheirStates) {
    const auto one = claim(kAnn);
    const auto two = claim(kBob, kCities.at(1, 0));
    const auto three = claim(kCat, kCities.at(2, 0));
    ASSERT_EQ(run(kBob, &AreaCommands::transfer, two, kAnn), std::nullopt);
    const auto founded = ask(kAnn, &RegionCommands::found, one, "State");
    ASSERT_TRUE(founded);
    const auto state = founded->regions.put.front().id;
    ASSERT_EQ(run(kAnn, &RegionCommands::invite, state, std::vector{two, three}), std::nullopt);
    ASSERT_EQ(run(kAnn, &RegionCommands::accept, state, two), std::nullopt);
    ASSERT_EQ(run(kCat, &RegionCommands::accept, state, three), std::nullopt);

    ASSERT_TRUE(operate(&OperatorCommands::remove, kAnn));
    const auto* region = office_.books().regions.regions().find(state);
    ASSERT_NE(region, nullptr);
    EXPECT_EQ(region->members, (std::vector{three}));
}

}  // namespace
}  // namespace vw::land
