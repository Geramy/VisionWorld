#include "../Support/InventoryWorld.hpp"
#include "../Support/LandWorld.hpp"

#include <VWFiles/Shelf/FileName.hpp>
#include <VWLand/Office/ModelCommands.hpp>
#include <VWLand/Office/ThingCommands.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWStorage/Mail/OrderShelf.hpp>
#include <VWStorage/Tool/ModelTable.hpp>

namespace vw::storage {
namespace {

using namespace land;

things::ModelFacts model(std::uint8_t number) {
    things::ModelFacts facts{.form = {.bytes = 40'000, .triangles = 1'000, .made = {1'000, 0, 200}},
                             .pages = {{{}, 87'000}, {{}, 22'000}},
                             .materials = 3};
    facts.form.file.fill(number);
    facts.pages[0].file.fill(100);
    facts.pages[1].file.fill(static_cast<std::uint8_t>(100 + number));
    return facts;
}

class StoredModelsTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (IsSkipped()) {
            return;
        }
        make_tables();
        world_ = std::make_unique<LandWorld>(address(), std::uint16_t{1});
        world_->enrol_everyone();
        world_->claim(kAnn, kPlace);
        for (std::uint8_t i = 1; i <= 3; ++i) {
            ASSERT_TRUE(world_->ask(kBob, &ModelCommands::add, model(i), ModelRules{})) << world_->problem();
        }
    }

    Outcome<LandChanges> place(std::uint8_t number) {
        const auto form = model(number).form;
        return world_->ask(kAnn, &ThingCommands::place, kPlace,
                           things::ThingForm{.size = form.scaled_to(2'000), .model = form},
                           things::ThingPose{.place = things::ThingPlace::at({10, 2, 3})}, 3.0F);
    }

    static inline const CityPlace kPlace = kCities.at(-2, 7);
    std::unique_ptr<LandWorld> world_;
};

TEST_F(StoredModelsTest, ARestartKeepsThemAndWhatLooksLikeThem) {
    const auto placed = place(1);
    ASSERT_TRUE(placed) << world_->problem();
    const LandWorld again{address(), 1};
    for (std::uint8_t i = 1; i <= 3; ++i) {
        const auto name = model(i).form.file;
        ASSERT_NE(again.books().models.find(name), nullptr);
        EXPECT_EQ(*again.books().models.find(name), *world_->books().models.find(name));
        EXPECT_EQ(again.books().models.find(name)->pages, model(i).pages);
    }
    const auto& thing = placed->things.put.front();
    EXPECT_EQ(*again.books().things.things().find(thing.key()), thing);
}

TEST_F(StoredModelsTest, WhatIsTakenAwayStaysAway) {
    ASSERT_TRUE(place(1));
    Connection connection{address()};
    OrderShelf orders{connection};
    EXPECT_FALSE(orders.place(TakeModel{model(9).form.file}));
    ASSERT_TRUE(orders.place(TakeModel{model(1).form.file}));
    ASSERT_EQ(orders.all().size(), 1U);
    EXPECT_EQ(orders.all().front().what, (std::variant<SuspendPerson, HideThings, TakeThing, TakeModel>{
                                             TakeModel{model(1).form.file}}));
    ASSERT_TRUE(world_->operate(&OperatorCommands::take_model, model(1).form.file));
    EXPECT_EQ(count("SELECT count(*) FROM things"), 0);
    const auto lines = ModelTable{connection}.lines_about(kBob);
    ASSERT_EQ(lines.size(), 4U);
    EXPECT_EQ(lines[0], "3 imported");
    EXPECT_NE(lines[1].find("1000 triangles, 3 materials, 149000 new bytes"), std::string::npos) << lines[1];
    EXPECT_NE(lines[1].find("taken away"), std::string::npos) << lines[1];
    LandWorld again{address(), 1};
    const auto refused = again.ask(kAnn, &ModelCommands::add, model(1), ModelRules{});
    ASSERT_FALSE(refused);
    EXPECT_EQ(refused.refusal(), Refusal::TakenAway);
}

TEST_F(StoredModelsTest, ARestartKeepsPaintedSkinsAndWhoWearsThem) {
    auto skin = model(9);
    skin.kind = things::ModelKind::Skin;
    skin.form = {.file = skin.form.file, .bytes = 200};
    ASSERT_TRUE(world_->ask(kBob, &ModelCommands::add, skin, ModelRules{})) << world_->problem();
    avatar::AvatarLook look;
    look.set_painted_skin(skin.form.file);
    ASSERT_TRUE(world_->ask(kAnn, &PeopleCommands::wear, look)) << world_->problem();
    const LandWorld again{address(), 1};
    ASSERT_NE(again.books().models.find(skin.form.file), nullptr);
    EXPECT_EQ(*again.books().models.find(skin.form.file), *world_->books().models.find(skin.form.file));
    EXPECT_EQ(again.books().people.people().find(kAnn)->look, look);
    Connection connection{address()};
    const auto lines = ModelTable{connection}.lines_about(kAnn);
    ASSERT_EQ(lines.size(), 2U);
    EXPECT_EQ(lines[1], "wears " + files::FileName::of(skin.form.file) + ", brought by person " +
                            std::to_string(static_cast<std::uint64_t>(kBob)));
}

TEST_F(StoredModelsTest, FindsWhatNobodyKeeps) {
    InventoryWorld bob{address(), kBob};
    ASSERT_EQ(bob.run(&inventory::InventoryRules::keep, inventory::kTop, inventory::EntryKind::Thing, "Bench",
                      packets::ModelWire::bytes_of(model(2).form)),
              Saving::Saved);
    const auto placed = place(3);
    ASSERT_TRUE(placed);
    ASSERT_TRUE(world_->operate(&OperatorCommands::take_thing, placed->things.put.front().key()));
    ASSERT_EQ(count("SELECT count(*) FROM things_at_home WHERE model IS NOT NULL"), 1);
    const auto unused = bob.store().unused_of({model(1).form, model(2).form, model(3).form});
    ASSERT_TRUE(unused) << bob.problem();
    ASSERT_EQ(unused->size(), 1U);
    EXPECT_EQ(unused->front(), model(1).form);

    ASSERT_TRUE(world_->operate(&OperatorCommands::forget_models, std::vector{model(1).form.file}));
    EXPECT_EQ(count("SELECT count(*) FROM imported_models"), 2);
    EXPECT_EQ(count("SELECT count(*) FROM model_pages"), 4);
}

TEST_F(StoredModelsTest, WhoeverIsRemovedIsNoLongerNamed) {
    ASSERT_TRUE(place(1));
    ASSERT_TRUE(world_->operate(&OperatorCommands::remove, kBob)) << world_->problem();
    EXPECT_EQ(count("SELECT count(*) FROM imported_models WHERE importer IS NULL"), 3);
    const LandWorld again{address(), 1};
    EXPECT_EQ(again.books().models.find(model(1).form.file)->importer, PersonId{});
    EXPECT_EQ(again.books().things.things().size(), 1U);
}

}  // namespace
}  // namespace vw::storage
