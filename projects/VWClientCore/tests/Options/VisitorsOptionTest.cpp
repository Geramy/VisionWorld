#include <VWClientCore/Options/VisitorsOption.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace vw::client {
namespace {

constexpr AreaId kLand{9};

class VisitorsOptionTest : public ::testing::Test {
protected:
    VisitorsOptionTest() {
        owned_by(PersonId{1});
        target_.land->facts.options.add(land::LandOption::ManageRights);
    }

    void owned_by(land::LandOwner who) {
        auto plan = std::make_shared<land::CityPlan>();
        plan->name = "Riverside";
        plan->areas = {{.id = kLand, .owner = 0}};
        plan->owners = {{.who = who, .name = "Owner"}};
        if (!target_.land) {
            target_.land = LandNews{.facts = {.area = kLand}, .city = {}};
        }
        target_.land->city = std::move(plan);
    }
    [[nodiscard]] std::vector<std::string> names() const {
        std::vector<std::string> names;
        for (const auto& row : visitors_.steps(target_)) {
            names.push_back(row.name);
        }
        return names;
    }

    using Names = std::vector<std::string>;

    Target target_{.abilities = {Ability::Ground}};
    std::shared_ptr<RightsLink> rights_ = std::make_shared<RightsLink>();
    int opened_ = 0;
    Option visitors_ = VisitorsOption::make(rights_, [this] { ++opened_; });
};

TEST_F(VisitorsOptionTest, IsForThoseWhoManageLandThatCanBeClosed) {
    EXPECT_TRUE(visitors_.applies(target_));
    target_.land->facts.state = land::LandState::Road;
    EXPECT_FALSE(visitors_.applies(target_));
    target_.land->facts.state = land::LandState::Owned;
    target_.land->facts.options = {};
    EXPECT_FALSE(visitors_.applies(target_));
    target_.land.reset();
    EXPECT_FALSE(visitors_.applies(target_));
}

TEST_F(VisitorsOptionTest, NamesWhoseFriendsMayCome) {
    EXPECT_EQ(names(),
              (Names{"Everyone", "Only friends of the owner", "Nobody else", "Choose people"}));
    target_.land->facts.options.add(land::LandOption::Give);
    EXPECT_EQ(names(), (Names{"Everyone", "Only my friends", "Nobody else", "Choose people"}));
    owned_by(GroupId{3});
    EXPECT_EQ(names(), (Names{"Everyone", "Nobody else", "Choose people"}));
}

TEST_F(VisitorsOptionTest, AsksForWhatWasChosen) {
    const auto rows = visitors_.steps(target_);
    rows[2].act(target_);
    const auto wishes = rights_->take_wishes();
    ASSERT_EQ(wishes.size(), 1U);
    const auto* wish = std::get_if<RightsLink::LetIn>(&wishes[0]);
    ASSERT_NE(wish, nullptr);
    EXPECT_EQ(wish->area, kLand);
    EXPECT_EQ(wish->who, Visitors::Nobody);
    EXPECT_EQ(opened_, 0);

    rows[3].act(target_);
    EXPECT_EQ(opened_, 1);
    EXPECT_EQ(rights_->view()->place.area, kLand);
    EXPECT_EQ(rights_->view()->place.city, "Riverside");
}

}  // namespace
}  // namespace vw::client
