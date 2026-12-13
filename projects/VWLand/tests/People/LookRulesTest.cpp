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

TEST_F(LookRulesTest, NobodyWearsWhatDoesNotExist) {
    avatar::AvatarLook look;
    look.wear(avatar::Skeleton::kSlots.id_at(1), {.id = avatar::LookItemId{5}});
    EXPECT_EQ(run(look_rules_.wear(kAnn, look)), Refusal::NoSuchItem);
    EXPECT_FALSE(people_.people().find(kAnn)->look);
}

}  // namespace
}  // namespace vw::land
