#include "../Things/ThingsFixture.hpp"

#include <VWLand/Office/ModelCommands.hpp>
#include <VWLand/Office/ModelUse.hpp>

namespace vw::land {
namespace {

Sha256::Digest name(std::uint8_t number) {
    Sha256::Digest digest{};
    digest.fill(number);
    return digest;
}

things::ModelFacts skin(std::uint8_t number) {
    return {.form = {.file = name(number), .bytes = 200},
            .pages = {{name(100), 1'000}, {name(101), 1'000}, {name(102), 1'000}},
            .kind = things::ModelKind::Skin};
}

avatar::AvatarLook look_in(std::uint8_t number) {
    avatar::AvatarLook look;
    EXPECT_TRUE(look.set_person("ada"));
    look.set_painted_skin(name(number));
    return look;
}

class PaintedSkinsTest : public ThingsFixture {
protected:
    void SetUp() override {
        ThingsFixture::SetUp();
        ASSERT_EQ(run(kAnn, &ModelCommands::add, skin(1), ModelRules{}), std::nullopt);
    }

    std::optional<Refusal> wear(PersonId by, const avatar::AvatarLook& look) {
        return run(by, &PeopleCommands::wear, look);
    }
    /// What everyone sees.
    [[nodiscard]] bool is_seen_in(PersonId person, std::uint8_t number) const {
        const auto look = ModelUse{office_.books()}.look_of(person);
        return look && look->painted_skin() == name(number);
    }
};

TEST_F(PaintedSkinsTest, WhoeverBroughtItIsOnRecord) {
    const auto* known = office_.books().models.find(name(1));
    ASSERT_NE(known, nullptr);
    EXPECT_EQ(known->importer, kAnn);
    EXPECT_EQ(known->kind, things::ModelKind::Skin);
    EXPECT_EQ(known->new_bytes, 3'200U);
}

TEST_F(PaintedSkinsTest, OnlyWhatTheWorldHoldsIsWornAndShown) {
    EXPECT_EQ(wear(kAnn, look_in(2)), Refusal::NoSuchItem);
    EXPECT_FALSE(ModelUse{office_.books()}.look_of(kAnn));
    EXPECT_EQ(wear(kAnn, look_in(1)), std::nullopt);
    EXPECT_TRUE(is_seen_in(kAnn, 1));
}

TEST_F(PaintedSkinsTest, AThingIsNoSkinAndASkinIsNoThing) {
    claim(kAnn, kCity);
    const things::ModelFacts bench{.form = {.file = name(3), .bytes = 10, .triangles = 9, .made = {100, 100, 100}}};
    ASSERT_EQ(run(kAnn, &ModelCommands::add, bench, ModelRules{}), std::nullopt);
    EXPECT_EQ(wear(kAnn, look_in(3)), Refusal::NoSuchItem);
    EXPECT_EQ(ModelUse{office_.books()}.objection_to(skin(1).form), Refusal::NoSuchThing);
}

TEST_F(PaintedSkinsTest, WhatIsHiddenIsTheUsualSkinForEveryone) {
    ASSERT_EQ(wear(kAnn, look_in(1)), std::nullopt);
    ASSERT_EQ(wear(kBob, look_in(1)), std::nullopt);
    const auto hidden = operate(&OperatorCommands::hide_things, kAnn, true);
    ASSERT_TRUE(hidden);
    EXPECT_EQ(hidden->people.people.put.size(), 2U) << "both look different now";
    EXPECT_FALSE(is_seen_in(kAnn, 1));
    EXPECT_FALSE(is_seen_in(kBob, 1));
    EXPECT_EQ(ModelUse{office_.books()}.look_of(kAnn)->person(), "ada");
    ASSERT_TRUE(operate(&OperatorCommands::hide_things, kAnn, false));
    EXPECT_TRUE(is_seen_in(kAnn, 1));
    EXPECT_TRUE(is_seen_in(kBob, 1));
}

TEST_F(PaintedSkinsTest, WhatIsTakenAwayIsTakenOff) {
    ASSERT_EQ(wear(kBob, look_in(1)), std::nullopt);
    ASSERT_TRUE(operate(&OperatorCommands::take_model, name(1)));
    EXPECT_FALSE(office_.books().people.people().find(kBob)->look->painted_skin());
    EXPECT_EQ(wear(kBob, look_in(1)), Refusal::TakenAway);
    EXPECT_EQ(run(kAnn, &ModelCommands::add, skin(1), ModelRules{}), Refusal::TakenAway);
}

TEST_F(PaintedSkinsTest, WhatNobodyWearsIsForgotten) {
    ASSERT_EQ(wear(kAnn, look_in(1)), std::nullopt);
    EXPECT_TRUE(ModelUse{office_.books()}.unused(Time::max()).empty());
    ASSERT_EQ(wear(kAnn, {}), std::nullopt);
    EXPECT_EQ(ModelUse{office_.books()}.unused(Time::max()).size(), 1U);
    ASSERT_TRUE(operate(&OperatorCommands::forget_models, std::vector{name(1)}));
    EXPECT_FALSE(office_.books().models.contains(name(1)));
}

}  // namespace
}  // namespace vw::land
