#include "PeopleFixture.hpp"

#include <VWLand/People/LookRules.hpp>

namespace vw::land {
namespace {

class LookRulesTest : public PeopleFixture {
protected:
    LookRules look_rules_{people_};
};

TEST_F(LookRulesTest, PeopleLookAsTheyChose) {
    avatar::AvatarLook look;
    ASSERT_TRUE(look.set_person("emi"));
    EXPECT_FALSE(people_.people().find(kAnn)->look);
    EXPECT_EQ(run(look_rules_.wear(kAnn, look)), std::nullopt);
    EXPECT_EQ(people_.people().find(kAnn)->look, look);
    EXPECT_FALSE(people_.people().find(kBob)->look);
    EXPECT_EQ(run(look_rules_.wear(PersonId{99}, look)), Refusal::NoSuchPerson);
}

TEST_F(LookRulesTest, ClothesMayBeNewerThanTheServer) {
    avatar::AvatarLook look;
    look.wear(avatar::LookSlot::Outfit, {.id = avatar::LookItemId{70'000}});
    look.wear(avatar::LookSlot::Hat, {.id = avatar::LookItemId{1}});
    EXPECT_EQ(run(look_rules_.wear(kAnn, look)), std::nullopt);
    EXPECT_EQ(people_.people().find(kAnn)->look, look);
}

TEST_F(LookRulesTest, NobodyWearsAnythingInsteadOfUnderwear) {
    avatar::AvatarLook look;
    look.wear(avatar::LookSlot::Underwear, {.id = avatar::LookItemId{5}});
    EXPECT_EQ(run(look_rules_.wear(kAnn, look)), Refusal::NoSuchItem);
    EXPECT_FALSE(people_.people().find(kAnn)->look);
}

TEST_F(LookRulesTest, NobodyIsToldOfASkinThatTheWorldDoesNotHold) {
    avatar::AvatarLook look;
    look.set_painted_skin(Sha256::of({}));
    EXPECT_EQ(run(look_rules_.wear(kAnn, look)), Refusal::NoSuchItem);
    EXPECT_FALSE(people_.people().find(kAnn)->look);
}

}  // namespace
}  // namespace vw::land
