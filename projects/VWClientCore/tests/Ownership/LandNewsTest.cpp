#include <VWClientCore/Ownership/LandNews.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

std::shared_ptr<const land::CityPlan> city_of_ann() {
    land::CityPlan city;
    city.areas = {{.id = AreaId{9}, .owner = std::uint16_t{0}}};
    city.owners = {{PersonId{7}, "Ann"}};
    return std::make_shared<const land::CityPlan>(city);
}

TEST(LandNewsTest, SaysWhoseLandItIs) {
    LandNews land{.facts = {.state = land::LandState::Free}};
    EXPECT_EQ(land.title(), "Free land");
    land.facts.claim_refusal = land::Refusal::KeptForAll;
    EXPECT_EQ(land.title(), "Land for everyone");
    land.facts.state = land::LandState::Road;
    EXPECT_EQ(land.title(), "Public road");
    land.facts.state = land::LandState::Owned;
    EXPECT_EQ(land.title(), "Someone's land") << "the city is too far away";
    land.city = city_of_ann();
    EXPECT_EQ(land.title(), "Land of Ann");
    land.facts.state = land::LandState::Closed;
    EXPECT_EQ(land.title(), "Closed land of Ann");
}

TEST(LandNewsTest, LemonHidesBlockedOwnersAndClosedLandOwners) {
    LandNews land{.facts = {.state = land::LandState::Owned}, .city = city_of_ann()};
    EXPECT_EQ(land.title_for_lemon(false), "Land of Ann");
    EXPECT_EQ(land.title_for_lemon(true), "Someone's land");
    land.facts.actions = land::ActionSet::all();
    EXPECT_EQ(land.title_for_lemon(true), "Your land");
    land.facts.state = land::LandState::Closed;
    EXPECT_EQ(land.title_for_lemon(false), "This land is closed to you.");
    EXPECT_EQ(land.title_for_lemon(true), "This land is closed to you.");
}

TEST(LandNewsTest, KnowsWhoMayDoEverything) {
    const LandNews land{.facts = {.state = land::LandState::Owned, .actions = land::ActionSet::all()},
                        .city = city_of_ann()};
    EXPECT_EQ(land.title(), "Your land");
}

}  // namespace
}  // namespace vw::client
