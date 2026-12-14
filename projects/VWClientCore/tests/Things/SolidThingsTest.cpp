#include <VWClientCore/Things/SolidThings.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

const land::CityPlace kCity = kCities.at(5, -3);
const things::ThingSquare kHere{.city = kCity, .x = 0, .z = 0};

/// The player entered the world 500 m into the city.
class SolidThingsTest : public testing::Test {
protected:
    /// `x` and `z` are from the player, `bottom` above the sea.
    void put(std::uint64_t id, const things::ThingForm& form, float x, float bottom, float z) {
        const auto half = form.size.metres().y / 2.0F;
        things_.push_back({.id = ThingId{id},
                           .form = form,
                           .pose = {.place = things::ThingPlace::at(
                                        {500.0F + x, bottom + half, 500.0F + z})}});
    }
    void remove(std::uint64_t id) {
        std::erase_if(things_, [&](const auto& thing) { return thing.id == ThingId{id}; });
    }
    /// Until everything is in place. Returns how many frames that took.
    int follow() {
        hear();
        int frames = 0;
        do {
            solid_.follow(moment_, scene_);
            ++frames;
        } while (!solid_.is_complete() && frames < 10'000);
        return frames;
    }
    /// The server tells what is there now.
    void hear() {
        std::ranges::sort(things_, {}, &things::Thing::id);
        moment_.squares.clear();
        if (!things_.empty()) {
            moment_.squares[kHere] = std::make_shared<const std::vector<things::Thing>>(things_);
        }
    }
    [[nodiscard]] float step_back(float x, float metres) const {
        return solid_.in_the_way().allowed({x, 0.0F, 0.0F}, {0.0F, metres}, 1.0F).z;
    }
    [[nodiscard]] std::optional<float> floor_at(float x, float feet, float z) const {
        return solid_.in_the_way().floor_at({x, feet, z}, 0.0F, 1.0F);
    }

    ThingsMoment moment_;
    Scene scene_ = Scene{kCities.place(5, -3, {512.0F, 0.0F, 512.0F})}.moved_to(kCities.place(5, -3, {500.0F, 0.0F, 500.0F}));
    SolidThings solid_;

private:
    std::vector<things::Thing> things_;
};

constexpr things::ThingForm kWall{.shape = things::Shape::Box, .size = {10'000, 3'000, 200}};
constexpr things::ThingForm kTable{.shape = things::Shape::Box, .size = {2'000, 800, 2'000}};

TEST_F(SolidThingsTest, AWallStopsThemUntilItIsTakenAway) {
    EXPECT_FLOAT_EQ(step_back(0.0F, 5.0F), 5.0F);
    put(1, kWall, 0.0F, 0.0F, 3.0F);
    follow();
    EXPECT_NEAR(step_back(0.0F, 5.0F), 2.9F - 0.26F, 0.01F);
    EXPECT_FLOAT_EQ(step_back(0.0F, -5.0F), -5.0F);
    remove(1);
    follow();
    EXPECT_FLOAT_EQ(step_back(0.0F, 5.0F), 5.0F);
}

TEST_F(SolidThingsTest, WhatThePlayerJustMovesLetsThemThrough) {
    put(1, kWall, 0.0F, 0.0F, 3.0F);
    put(2, kWall, 0.0F, 0.0F, 4.0F);
    moment_.hidden = {ThingId{1}};
    follow();
    EXPECT_NEAR(step_back(0.0F, 5.0F), 3.9F - 0.26F, 0.01F);
    moment_.hidden.clear();
    follow();
    EXPECT_NEAR(step_back(0.0F, 5.0F), 2.9F - 0.26F, 0.01F);
}

TEST_F(SolidThingsTest, TheyStayWhereTheyAreWhenTheSceneMovesAlong) {
    put(1, kWall, 0.0F, 0.0F, 3.0F);
    for (std::uint64_t i = 2; i < 500; ++i) {
        put(i, kTable, 20.0F, static_cast<float>(i), 0.0F);
    }
    put(500, kTable, 0.0F, 0.0F, 0.0F);
    follow();
    const auto before = scene_;
    scene_ = scene_.moved_to(scene_.at({0.0F, 0.0F, 1.0F}));
    solid_.carry(SceneMove::between(before, scene_));
    EXPECT_NEAR(step_back(0.0F, 5.0F), 1.9F - 0.26F, 0.01F);
    EXPECT_NEAR(floor_at(0.0F, 0.8F, -1.0F).value_or(0.0F), 0.8F, 0.001F) << "nobody falls";
    EXPECT_EQ(follow(), 1) << "nothing is put into place again";
}

TEST_F(SolidThingsTest, TheyAreThereAfterALongJourney) {
    put(1, kWall, 0.0F, 0.0F, 3.0F);
    follow();
    const auto home = std::exchange(scene_, scene_.moved_to(scene_.at({300'000.0F, 0.0F, 0.0F})));
    follow();
    EXPECT_FLOAT_EQ(step_back(0.0F, 5.0F), 5.0F);
    scene_ = home;
    follow();
    EXPECT_NEAR(step_back(0.0F, 5.0F), 2.9F - 0.26F, 0.01F);
}

TEST_F(SolidThingsTest, NobodyFallsWhileOtherThingsChange) {
    put(1, kTable, 0.0F, 0.0F, 0.0F);
    for (std::uint64_t i = 2; i < 500; ++i) {
        put(i, kTable, 20.0F, static_cast<float>(i), 0.0F);
    }
    EXPECT_GT(follow(), 4);
    EXPECT_NEAR(floor_at(0.0F, 0.8F, 0.0F).value_or(0.0F), 0.8F, 0.001F);
    for (std::uint64_t i = 2; i < 500; ++i) {
        remove(i);
        put(i, kTable, 25.0F, static_cast<float>(i), 0.0F);
    }
    // A single frame has no time for all of them.
    hear();
    solid_.follow(moment_, scene_);
    EXPECT_FALSE(solid_.is_complete());
    EXPECT_NEAR(floor_at(0.0F, 0.8F, 0.0F).value_or(0.0F), 0.8F, 0.001F);
}

TEST_F(SolidThingsTest, PeopleWalkUpARamp) {
    put(1, {.shape = things::Shape::Ramp, .size = {3'000, 2'000, 6'000}}, 0.0F, 0.0F, 4.0F);
    follow();
    for (const auto z : {1.5F, 3.0F, 4.0F, 6.5F}) {
        EXPECT_NEAR(floor_at(0.0F, (z - 1.0F) / 3.0F, z).value_or(0.0F), (z - 1.0F) / 3.0F, 0.002F);
    }
}

TEST_F(SolidThingsTest, LooseAndPhantomThingsDoNotBlockWalkers) {
    put(1, kWall, 0.0F, 0.0F, 3.0F);
    follow();
    EXPECT_NEAR(step_back(0.0F, 5.0F), 2.9F - 0.26F, 0.01F);

    // Switch to Loose -> no longer a static wall.
    remove(1);
    put(1, kWall, 0.0F, 0.0F, 3.0F);
    // Access via moment_ directly for Hold::Loose and Hold::Phantom.
    hear();
    auto copy = *moment_.squares[kHere];
    copy[0].hold = things::Hold::Loose;
    moment_.squares[kHere] = std::make_shared<const std::vector<things::Thing>>(copy);
    solid_.follow(moment_, scene_);
    EXPECT_FLOAT_EQ(step_back(0.0F, 5.0F), 5.0F);

    // Switch to Phantom -> still walk-through.
    copy[0].hold = things::Hold::Phantom;
    moment_.squares[kHere] = std::make_shared<const std::vector<things::Thing>>(copy);
    solid_.follow(moment_, scene_);
    EXPECT_FLOAT_EQ(step_back(0.0F, 5.0F), 5.0F);

    // Switch back to Fixed -> blocks again.
    copy[0].hold = things::Hold::Fixed;
    moment_.squares[kHere] = std::make_shared<const std::vector<things::Thing>>(copy);
    solid_.follow(moment_, scene_);
    EXPECT_NEAR(step_back(0.0F, 5.0F), 2.9F - 0.26F, 0.01F);
}

}  // namespace
}  // namespace vw::client
