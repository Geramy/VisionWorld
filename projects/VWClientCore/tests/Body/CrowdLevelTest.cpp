#include "../Movement/FlatGround.hpp"

#include <VWClientCore/Body/Crowd.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

using avatar::Vector3;

/// Rows of ten people in front of the viewer.
class CrowdLevelTest : public testing::Test {
protected:
    [[nodiscard]] std::vector<Crowd::Person> people(std::size_t count, float nearest = 1.5F) const {
        std::vector<Crowd::Person> all;
        for (std::size_t i = 0; i < count; ++i) {
            const auto metres = nearest + static_cast<float>(i / 10) * 1.6F;
            all.push_back({.player = PlayerId{i + 1},
                           .place = {.feet = {static_cast<float>(i % 10), 0.0F, -metres}},
                           .metres_away = metres,
                           .shape = &shape_});
        }
        return all;
    }
    void show(const std::vector<Crowd::Person>& everyone, int frames = 1) {
        for (int frame = 0; frame < frames; ++frame) {
            crowd_.advance(everyone, kViewer, ground_, 1.0F / 90.0F);
        }
    }
    [[nodiscard]] auto count(const std::vector<Crowd::Person>& everyone, auto matches) const {
        std::ptrdiff_t found = 0;
        for (std::size_t i = 0; i < everyone.size(); ++i) {
            found += everyone[i].is_in_view && matches(crowd_.detail(i)) ? 1 : 0;
        }
        return found;
    }
    static bool is_finest(const DetailChange& detail) { return detail.now == 0; }
    static bool is_changing(const DetailChange& detail) { return detail.share < 1.0F; }

    static constexpr Vector3 kViewer{0.0F, 1.6F, 0.0F};
    BodyShape shape_;
    FlatGround ground_;
    Crowd crowd_;
};

TEST_F(CrowdLevelTest, WhoComesIntoViewHasTheRightLevelAtOnce) {
    auto everyone = people(100);
    show(everyone);
    EXPECT_EQ(count(everyone, is_changing), 0);
    const auto finest = count(everyone, is_finest);
    EXPECT_GT(finest, 0);
    EXPECT_LT(finest, 10);

    std::ranges::for_each(everyone, [](auto& person) { person.is_in_view = false; });
    show(everyone, 900);
    std::ranges::for_each(everyone, [](auto& person) { person.is_in_view = true; });
    show(everyone);
    EXPECT_EQ(count(everyone, is_changing), 0);
    EXPECT_EQ(count(everyone, is_finest), finest);
}

TEST_F(CrowdLevelTest, NobodyCountsWhoIsOutOfView) {
    auto everyone = people(100);
    std::for_each(everyone.begin(), everyone.end() - 10, [](auto& person) { person.is_in_view = false; });
    for (std::size_t i = 90; i < 100; ++i) {
        everyone[i].metres_away = 2.0F;
    }
    show(everyone);
    EXPECT_EQ(count(everyone, is_finest), 10);
}

TEST_F(CrowdLevelTest, OnlyAFewChangeAtATimeAndAllGetThere) {
    show(people(10, 20.0F));
    const auto near = people(10);
    float last = 0.0F;
    for (int frame = 0; frame < 120; ++frame) {
        show(near);
        EXPECT_LE(count(near, is_changing), 6);
        const auto& first = crowd_.detail(0);
        EXPECT_EQ(first.now, 0U);
        EXPECT_EQ(first.before, DetailLevel::at(20.0F, 0));
        EXPECT_GE(first.share, last);
        last = first.share;
    }
    EXPECT_EQ(count(near, is_changing), 0);
    // The last two are too close to the limit of 10.
    EXPECT_EQ(count(near, is_finest), 8);
}

TEST_F(CrowdLevelTest, ACoarserPictureShowsPlainerPeopleAndASharperOneNoFiner) {
    const auto far = people(10, 8.0F);
    for (const auto& [sharpness, as_if] : {std::pair{1.0F, 8.0F}, {0.5F, 16.0F}, {0.1F, 80.0F}, {3.0F, 8.0F}}) {
        Crowd crowd;
        crowd.draw_as_near(1.0F, sharpness);
        crowd.advance(far, kViewer, ground_, 1.0F / 90.0F);
        EXPECT_EQ(crowd.detail(0).now, DetailLevel::at(as_if, 0)) << sharpness;
    }
}

TEST_F(CrowdLevelTest, WhoWalksAwayChangesOnceToEachLevelAndSoftly) {
    std::size_t last = 0;
    show(people(1, 1.0F));
    for (float metres = 1.0F; metres < 60.0F; metres += 1.5F / 90.0F) {
        // Nobody stands quite still.
        const auto sway = 0.05F * std::sin(metres * 40.0F);
        show(people(1, metres + sway));
        const auto& detail = crowd_.detail(0);
        if (detail.now != last) {
            EXPECT_EQ(detail.now, last + 1);
            EXPECT_EQ(detail.before, last);
            EXPECT_LT(detail.share, 0.1F);
        }
        last = detail.now;
    }
    EXPECT_EQ(last, avatar::Skeleton::kLevels.size() - 1);
}

TEST_F(CrowdLevelTest, FinerLevelsComeBackWhenTheViewEmpties) {
    show(people(100));
    const auto few = people(10);
    show(few);
    EXPECT_LT(count(few, is_finest), 8);
    show(few, 2000);
    EXPECT_GE(count(few, is_finest), 8);
    show(few, 100);
    EXPECT_EQ(count(few, is_changing), 0);
}

TEST_F(CrowdLevelTest, NobodyChangesBackAndForthWhenOneMoreComesAndGoes) {
    const auto everyone = people(60);
    const auto one_more = people(61);
    show(everyone, 400);
    int changes = 0;
    for (int second = 0; second < 20; ++second) {
        show(second % 2 == 0 ? one_more : everyone, 90);
        changes += count(everyone, is_changing) > 0 ? 1 : 0;
    }
    EXPECT_EQ(changes, 0);
}

}  // namespace
}  // namespace vw::client
