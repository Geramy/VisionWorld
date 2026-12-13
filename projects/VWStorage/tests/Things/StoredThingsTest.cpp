#include "../Support/LandWorld.hpp"

#include <VWLand/Office/ThingCommands.hpp>

#include <vector>

namespace vw::storage {
namespace {

using namespace land;

/// Ann's city, where Bob may build too.
class StoredThingsTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (IsSkipped()) {
            return;
        }
        make_tables();
        world_ = std::make_unique<LandWorld>(address(), std::uint16_t{0xFFFF});
        world_->enrol_everyone();
        city_ = world_->claim(kAnn, kPlace);
        ASSERT_TRUE(
            world_->ask(kAnn, &AreaCommands::give, city_, kBob, Grant{{Action::Build}, {}}));
    }

    static ThingId place(LandWorld& world, PersonId by, const things::ThingForm& form,
                         const things::ThingPose& pose) {
        const auto outcome =
            world.ask(by, &ThingCommands::place, kPlace, form, pose, 3.0F);
        EXPECT_TRUE(outcome);
        return outcome ? outcome->things.put.front().key() : ThingId{};
    }
    static things::ThingPose at(float x, float y, float z) {
        return {.place = things::ThingPlace::at({x, y, z})};
    }

    inline static const CityPlace kPlace = kCities.at(-2, 7);
    std::unique_ptr<LandWorld> world_;
    AreaId city_{};
};

TEST_F(StoredThingsTest, ARestartKeepsThemExactly) {
    const things::ThingForm ball{.shape = things::Shape::Ball,
                                 .material = things::Material::Cloth,
                                 .color = things::ThingForm::kWhite,
                                 .size = things::ThingSize::cube(things::ThingSize::kLargest)};
    const things::ThingPose turned{.place = {.x = 3'333'333, .y = -7'654'321, .z = 44'444'444},
                                   .turn = things::ThingTurn::of({0.1F, -0.9F, -0.3F, 0.2F})};
    const auto first = place(*world_, kAnn, ball, turned);
    const auto moved = place(*world_, kBob, {}, at(1, 2, 3));
    const auto removed = place(*world_, kBob, {}, at(1, 2, 3));
    const things::ThingForm ramp{.shape = things::Shape::Ramp, .size = {10, 20, 30}};
    ASSERT_TRUE(world_->ask(kBob, &ThingCommands::change, moved, ramp, turned, 3.0F));
    ASSERT_TRUE(world_->ask(kBob, &ThingCommands::remove, removed));

    const LandWorld again{address(), 0xFFFF};

    const auto& things = again.books().things.things();
    EXPECT_EQ(things.size(), 2U);
    for (const auto id : {first, moved}) {
        ASSERT_NE(things.find(id), nullptr);
        EXPECT_EQ(*things.find(id), *world_->books().things.things().find(id));
    }
    EXPECT_EQ(things.find(moved)->thing.form, ramp);
    EXPECT_EQ(count("SELECT count(*) FROM things_at_home"), 0) << "Bob took his own away";
}

TEST_F(StoredThingsTest, WhatIsSentHomeIsKept) {
    const auto bobs = place(*world_, kBob, {}, at(10, 2, 3));
    ASSERT_TRUE(world_->ask(kAnn, &ThingCommands::remove, bobs));
    place(*world_, kBob, {}, at(20, 2, 3));
    place(*world_, kAnn, {}, at(30, 2, 3));

    ASSERT_TRUE(world_->ask(kAnn, &AreaCommands::let_go, city_));

    EXPECT_EQ(count("SELECT count(*) FROM things"), 0);
    EXPECT_EQ(count("SELECT count(*) FROM things_at_home WHERE owner = 2"), 2);
    EXPECT_EQ(count("SELECT count(*) FROM things_at_home WHERE owner = 1 AND x = 30 * 65536"), 1);
}

TEST_F(StoredThingsTest, OfPeopleWhoAreRemovedNothingIsKept) {
    place(*world_, kBob, {}, at(10, 2, 3));
    const auto sent_home = place(*world_, kBob, {}, at(20, 2, 3));
    const auto anns = place(*world_, kAnn, {}, at(30, 2, 3));
    ASSERT_TRUE(world_->ask(kAnn, &ThingCommands::remove, sent_home));
    ASSERT_EQ(count("SELECT count(*) FROM things_at_home"), 1);

    ASSERT_TRUE(world_->operate(&OperatorCommands::remove, kBob)) << world_->problem();

    EXPECT_EQ(count("SELECT count(*) FROM things"), 1);
    EXPECT_EQ(count("SELECT count(*) FROM things_at_home"), 0);
    EXPECT_NE(world_->books().things.things().find(anns), nullptr);
}

TEST_F(StoredThingsTest, ARestartKeepsThemHidden) {
    place(*world_, kBob, {}, at(10, 2, 3));
    ASSERT_TRUE(world_->operate(&OperatorCommands::hide_things, kBob, true)) << world_->problem();

    LandWorld again{address(), 0xFFFF};
    const auto& people = again.books().people.people();
    EXPECT_TRUE(people.find(kBob)->has_hidden_things);
    EXPECT_FALSE(people.find(kAnn)->has_hidden_things);
    EXPECT_EQ(again.books().things.things().size(), 1U);
    ASSERT_TRUE(again.operate(&OperatorCommands::hide_things, kBob, false));
    EXPECT_FALSE((LandWorld{address(), 0xFFFF}.books().people.people().find(kBob)->has_hidden_things));
}

TEST_F(StoredThingsTest, OfTwoServersOnlyTheFirstChangesACity) {
    LandWorld other{address(), 2};
    const auto mine = place(*world_, kBob, {}, at(10, 2, 3));

    const auto late = other.ask(kBob, &ThingCommands::place, kPlace, things::ThingForm{},
                                at(12, 2, 3), 3.0F);

    ASSERT_FALSE(late);
    EXPECT_EQ(late.refusal(), Refusal::Overtaken);
    ASSERT_NE(other.books().things.things().find(mine), nullptr) << "it learns of the thing";
    ASSERT_TRUE(other.ask(kBob, &ThingCommands::remove, mine));
    const auto gone = world_->ask(kBob, &ThingCommands::change, mine, things::ThingForm{},
                                  at(12, 2, 3), 3.0F);
    ASSERT_FALSE(gone);
    EXPECT_EQ(gone.refusal(), Refusal::Overtaken);
    EXPECT_EQ(count("SELECT count(*) FROM things"), 0);
}

}  // namespace
}  // namespace vw::storage
