#include "../Things/ThingsFixture.hpp"

#include <VWLand/Office/ModelCommands.hpp>
#include <VWLand/Office/ModelUse.hpp>

namespace vw::land {
namespace {

constexpr std::uint64_t kMegabyte = 1U << 20U;

Sha256::Digest name(std::uint8_t number) {
    Sha256::Digest digest{};
    digest.fill(number);
    return digest;
}

/// A file of 1 MB with a page of 2 MB.
things::ModelFacts model(std::uint8_t number, std::uint8_t page) {
    return {.form = {.file = name(number),
                     .bytes = kMegabyte,
                     .triangles = 1'000,
                     .made = {1'000, 500, 200}},
            .pages = {{name(page), 2 * kMegabyte}},
            .materials = 4};
}

class ImportingTest : public ThingsFixture {
protected:
    void SetUp() override {
        ThingsFixture::SetUp();
        claim(kAnn, kCity);
    }

    std::optional<Refusal> import(PersonId by, const things::ModelFacts& facts) {
        return run(by, &ModelCommands::add, facts, rules_);
    }
    [[nodiscard]] static things::ThingForm look(const things::ModelFacts& facts) {
        return {.size = facts.form.made, .model = facts.form};
    }
    [[nodiscard]] const ImportedModel* known(std::uint8_t number) const {
        return office_.books().models.find(name(number));
    }

    ModelRules rules_;
};

TEST(ModelWeightsTest, WeighsEachPart) {
    constexpr ModelWeights weights{.per_megabyte = 100, .per_thousand_triangles = 10, .per_material = 5};
    static_assert(weights.of(0, 0, 0) == 0);
    EXPECT_EQ(weights.of(kMegabyte, 0, 0), 100U);
    EXPECT_EQ(weights.of(0, 2'000, 0), 20U);
    EXPECT_EQ(weights.of(0, 0, 3), 15U);
    EXPECT_EQ(weights.of(kMegabyte / 2, 1'500, 1), 50U + 15U + 5U);
    EXPECT_EQ(weights.of(1, 1, 0), 1U) << "rounded up once";
    constexpr std::uint64_t kAll = std::uint64_t{200} << 20U;
    EXPECT_EQ(weights.of(kAll, 300'000, 256), 20'000U + 3'000U + 1'280U);
}

TEST_F(ImportingTest, WritesDownWhoBroughtWhatAndWeighsIt) {
    ASSERT_EQ(import(kAnn, model(1, 100)), std::nullopt);
    const auto* first = known(1);
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->importer, kAnn);
    EXPECT_EQ(first->imported_at, kNow);
    EXPECT_EQ(first->materials, 4U);
    EXPECT_EQ(first->new_bytes, 3 * kMegabyte);
    EXPECT_EQ(first->weight, 300U + 10U + 20U);

    ASSERT_EQ(import(kBob, model(1, 100)), std::nullopt);
    EXPECT_EQ(known(1)->importer, kAnn) << "the first";
    ASSERT_EQ(import(kBob, model(2, 100)), std::nullopt);
    EXPECT_EQ(known(2)->new_bytes, kMegabyte) << "the page was there";
    EXPECT_EQ(known(2)->weight, 100U + 10U + 20U);
}

TEST_F(ImportingTest, NobodyImportsWithoutEnd) {
    rules_ = {.person_bytes = 7 * kMegabyte, .per_day = 3};
    EXPECT_EQ(import(kAnn, model(1, 100)), std::nullopt);
    EXPECT_EQ(import(kAnn, model(2, 101)), std::nullopt);
    EXPECT_EQ(import(kAnn, model(3, 102)), Refusal::ImportedEnough);
    EXPECT_EQ(import(kAnn, model(3, 101)), std::nullopt);
    rules_.person_bytes *= 10;
    EXPECT_EQ(import(kAnn, model(4, 101)), Refusal::ImportedEnough) << "three today";
    EXPECT_EQ(import(kBob, model(4, 101)), std::nullopt);
    auto wrong = model(5, 101);
    wrong.form.triangles = 0;
    EXPECT_EQ(import(kBob, wrong), Refusal::BadThing);
}

TEST_F(ImportingTest, OnlyWhatWasImportedCanStandSomewhere) {
    const auto facts = model(1, 100);
    EXPECT_EQ(objection(place(kAnn, at(50, 50), look(facts))), Refusal::NoSuchThing);
    ASSERT_EQ(import(kAnn, facts), std::nullopt);
    auto lie = look(facts);
    lie.model->triangles = 1;
    EXPECT_EQ(objection(place(kAnn, at(50, 50), lie)), Refusal::NoSuchThing);
    EXPECT_EQ(objection(place(kBob, at(50, 50), look(facts))), Refusal::NotAllowedHere);
    const auto placed = place(kAnn, at(50, 50), look(facts));
    ASSERT_TRUE(placed);
    const auto id = placed->things.put.front().key();
    EXPECT_EQ(run(kAnn, &ThingCommands::change, id, things::ThingForm{}, at(50, 50), 1.0F), Refusal::BadThing);
    EXPECT_EQ(move(kAnn, id, at(60, 50)), std::nullopt);
}

TEST_F(ImportingTest, TooManyTrianglesFindNoRoom) {
    auto facts = model(1, 100);
    facts.form.triangles = ThingLimits{}.triangles / 2 + 1;
    ASSERT_EQ(import(kAnn, facts), std::nullopt);
    ASSERT_TRUE(place(kAnn, at(50, 50), look(facts)));
    EXPECT_EQ(objection(place(kAnn, at(52, 50), look(facts))), Refusal::LandIsFull);
    EXPECT_TRUE(place(kAnn, at(100, 50), look(facts)));
}

TEST_F(ImportingTest, SomeSeeAPlainBoxInstead) {
    ASSERT_EQ(import(kBob, model(1, 100)), std::nullopt);
    const auto placed = place(kAnn, at(50, 50), look(model(1, 100)));
    ASSERT_TRUE(placed);
    const auto& thing = placed->things.put.front();
    const auto sees_it = [&](PersonId viewer) {
        const auto seen = ModelUse{office_.books()}.seen_by(viewer, thing);
        EXPECT_EQ(seen.form.size, thing.thing.form.size);
        return seen.form.model.has_value();
    };
    EXPECT_TRUE(sees_it(kCat));
    ASSERT_EQ(run(kCat, &PeopleCommands::block, kBob, "Bob"), std::nullopt);
    EXPECT_FALSE(sees_it(kCat));
    EXPECT_TRUE(sees_it(kAnn));
    ASSERT_TRUE(operate(&OperatorCommands::hide_things, kBob, true));
    EXPECT_FALSE(sees_it(kAnn));
    ASSERT_TRUE(operate(&OperatorCommands::hide_things, kBob, false));
    EXPECT_TRUE(sees_it(kAnn));
}

TEST_F(ImportingTest, WhatIsTakenAwayIsGoneForGood) {
    const auto facts = model(1, 100);
    ASSERT_EQ(import(kBob, facts), std::nullopt);
    ASSERT_TRUE(place(kAnn, at(50, 50), look(facts)));
    const auto other = placed(kAnn, at(90, 50));
    const auto taken = operate(&OperatorCommands::take_model, name(1));
    ASSERT_TRUE(taken);
    EXPECT_EQ(taken->log.front().about, static_cast<std::uint64_t>(kBob));
    EXPECT_TRUE(taken->sent_home.empty());
    EXPECT_EQ(office_.books().things.things().size(), 1U);
    EXPECT_NE(thing(other), nullptr);
    EXPECT_EQ(import(kAnn, facts), Refusal::TakenAway);
    EXPECT_EQ(objection(place(kAnn, at(50, 50), look(facts))), Refusal::TakenAway);
    EXPECT_TRUE(ModelUse{office_.books()}.files().empty());
}

TEST_F(ImportingTest, WhatNobodyUsesIsForgotten) {
    for (std::uint8_t i = 1; i <= 2; ++i) {
        ASSERT_EQ(import(kBob, model(i, 100)), std::nullopt);
    }
    ASSERT_TRUE(place(kAnn, at(50, 50), look(model(1, 100))));
    const auto unused = [&](Time since) { return ModelUse{office_.books()}.without_things(since); };
    EXPECT_TRUE(unused(kNow).empty()) << "it just came";
    ASSERT_EQ(unused(kNow + std::chrono::seconds{1}).size(), 1U);
    ASSERT_TRUE(operate(&OperatorCommands::remove, kBob));
    EXPECT_EQ(known(1)->importer, PersonId{});
    ASSERT_EQ(unused(Time{}).size(), 1U);
    EXPECT_EQ(unused(Time{}).front().file, name(2));
    ASSERT_TRUE(operate(&OperatorCommands::forget_models, std::vector{name(1), name(2)}));
    EXPECT_NE(known(1), nullptr) << "it stands somewhere";
    EXPECT_EQ(known(2), nullptr);
}

}  // namespace
}  // namespace vw::land
