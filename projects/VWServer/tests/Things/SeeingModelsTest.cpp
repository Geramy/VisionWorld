#include "../Ownership/LandTown.hpp"

namespace vw::server {
namespace {

using namespace things;

/// Bob imported something that stands in Ann's city, where Cat looks at it.
class SeeingModelsTest : public LandTown {
protected:
    static constexpr land::CityPlace kCity{.x = 3, .z = -2};

    void SetUp() override {
        LandTown::SetUp();
        for (const auto peer : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(enter(peer));
            stand(peer, ground_at(kCity.x, kCity.z, 300, 300));
        }
        claim(kAnn, kCity);
        facts_.form.file.fill(7);
        ASSERT_FALSE(desk_->records().import_model(person(kBob), facts_, {}));
        step();
        const auto height = ground_at(kCity.x, kCity.z, 305, 300).local().y();
        const PlaceThing place{kCity,
                               {.size = facts_.form.made, .model = facts_.form},
                               {.place = ThingPlace::at({305, height + 0.5F, 300})}};
        ASSERT_FALSE(desk_->build(*sessions_.find(kAnn), packets::VWThingRequestPacket{500, place}, ground_, now_));
        step();
        ASSERT_FALSE(transport_.heard[kAnn].answers.at(500).refusal());
    }

    /// What the player sees in its place. Nothing when it is gone.
    [[nodiscard]] std::optional<ThingForm> seen(PeerId peer) {
        const auto& squares = heard(peer).things;
        return squares.empty() ? std::nullopt
                               : std::optional{squares.begin()->second.begin()->second.form};
    }

    ModelFacts facts_{.form = {.bytes = 5'000, .triangles = 12, .made = {1'500, 800, 600}},
                      .materials = 1};
};

TEST_F(SeeingModelsTest, EveryoneSeesItButThoseWhoBlockedTheImporter) {
    for (const auto peer : {kAnn, kBob, kCat}) {
        ASSERT_TRUE(seen(peer));
        EXPECT_EQ(seen(peer)->model, facts_.form);
    }
    ASSERT_FALSE(ask(kCat, land::BlockPerson{person(kBob), "Bob"}).refusal());
    step();
    ASSERT_TRUE(seen(kCat));
    EXPECT_FALSE(seen(kCat)->model);
    EXPECT_EQ(seen(kCat)->size, facts_.form.made);
    EXPECT_TRUE(seen(kAnn)->model);
    ASSERT_FALSE(ask(kCat, land::UnblockPerson{person(kBob)}).refusal());
    step();
    EXPECT_TRUE(seen(kCat)->model);
}

TEST_F(SeeingModelsTest, ThoseWhoRunTheWorldHideItAndTakeItAway) {
    const auto carry_out = [&](const auto& order) {
        EXPECT_FALSE(desk_->carries_out({.id = 1, .what = order}));
        step();
        EXPECT_TRUE(desk_->carries_out({.id = 1, .what = order}));
        step();
    };
    carry_out(land::HideThings{person(kBob), true});
    EXPECT_FALSE(seen(kAnn)->model);
    carry_out(land::HideThings{person(kBob), false});
    EXPECT_TRUE(seen(kAnn)->model);
    carry_out(land::TakeModel{facts_.form.file});
    EXPECT_FALSE(seen(kAnn));
    EXPECT_TRUE(desk_->records().import_model(person(kAnn), facts_, {}));
}

}  // namespace
}  // namespace vw::server
