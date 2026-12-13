#include "../Movement/FlatGround.hpp"

#include <VWClientCore/Body/Crowd.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Bone;
using avatar::Vector3;

constexpr float kFrameSeconds = 1.0F / 90.0F;

class CrowdTest : public testing::Test {
protected:
    [[nodiscard]] Crowd::Person person(std::uint64_t id, const Vector3& feet, float yaw = 0.0F) const {
        return {.player = PlayerId{id},
                .place = {.feet = feet, .yaw = yaw},
                .metres_up = 0.0F,
                .metres_away = body::length(feet - kViewer),
                .shape = &shape_};
    }
    /// How often the head of the first is turned to its left, and how often to its right.
    std::pair<int, int> watch(const std::vector<Crowd::Person>& people) {
        std::pair<int, int> turned{};
        for (int frame = 0; frame < 2700; ++frame) {
            crowd_.advance(people, kViewer, ground_, kFrameSeconds);
            const auto& pose = crowd_.pose(0);
            const auto look = (pose.rotation(Bone::Neck) * pose.rotation(Bone::Head)).turn({0.0F, 0.0F, 1.0F});
            turned.first += look.x > 0.35F ? 1 : 0;
            turned.second += look.x < -0.35F ? 1 : 0;
        }
        return turned;
    }

    static constexpr Vector3 kViewer{0.0F, 1.6F, 40.0F};
    BodyShape shape_;
    FlatGround ground_;
    Crowd crowd_;
};

TEST_F(CrowdTest, PeopleLookAtWhoeverIsNearThem) {
    // Looking along -z, the left is towards -x.
    const auto left = watch({person(1, {0.0F, 0.0F, 30.0F}), person(2, {-1.2F, 0.0F, 29.0F})});
    EXPECT_GT(left.first, 3 * left.second + 300);
    const auto right = watch({person(1, {0.0F, 0.0F, 30.0F}), person(2, {1.2F, 0.0F, 29.0F})});
    EXPECT_GT(right.second, 3 * right.first + 300);
}

TEST_F(CrowdTest, EveryoneKeepsTheirPoseWhenTheOrderChanges) {
    const auto one = person(1, {0.0F, 0.0F, 30.0F});
    const auto two = person(2, {3.0F, 0.0F, 30.0F});
    for (int frame = 0; frame < 200; ++frame) {
        crowd_.advance(std::array{one, two}, kViewer, ground_, kFrameSeconds);
    }
    const auto pose = crowd_.pose(0);
    crowd_.advance(std::array{two, one}, kViewer, ground_, 0.0F);
    EXPECT_EQ(crowd_.pose(1).rotation(Bone::Spine), pose.rotation(Bone::Spine));
}

TEST_F(CrowdTest, NobodyLooksAtAFigureOnShow) {
    auto other = person(2, {1.2F, 0.0F, 29.0F});
    const auto seen = watch({person(1, {0.0F, 0.0F, 30.0F}), other});
    other.is_on_show = true;
    const auto shown = watch({person(1, {0.0F, 0.0F, 30.0F}), other});
    EXPECT_LT(2 * shown.second, seen.second);
}

TEST_F(CrowdTest, AFigureOnShowLooksStraightAhead) {
    auto shown = person(1, {0.0F, 0.0F, 30.0F});
    shown.is_on_show = true;
    for (int frame = 0; frame < 2700; ++frame) {
        crowd_.advance(std::array{shown}, kViewer, ground_, kFrameSeconds);
        const auto& pose = crowd_.pose(0);
        const auto look = (pose.rotation(Bone::Neck) * pose.rotation(Bone::Head)).turn({0.0F, 0.0F, 1.0F});
        ASSERT_LT(std::abs(look.x), 0.1F) << frame;
    }
}

TEST_F(CrowdTest, ABodyMayChangeWithoutAnyoneNoticingInTheirMotion) {
    auto places = BodyShape::Places{};
    for (std::size_t i = 0; i < places.size(); ++i) {
        places[i] = shape_.place(static_cast<Bone>(i)) * 1.1F;
    }
    const BodyShape taller{places};
    auto someone = person(1, {0.0F, 0.0F, 30.0F});
    const auto walk = [&](int frames) {
        for (int frame = 0; frame < frames; ++frame) {
            someone.place.feet.z -= 1.4F * kFrameSeconds;
            crowd_.advance(std::array{someone}, kViewer, ground_, kFrameSeconds);
        }
        return crowd_.pose(0);
    };
    walk(200);
    const auto before = walk(1);
    someone.shape = &taller;
    const auto after = walk(1);
    for (const auto bone : {Bone::Spine, Bone::Head, Bone::LeftUpperArm, Bone::LeftUpperLeg, Bone::RightUpperLeg}) {
        const auto& a = before.rotation(bone);
        const auto& b = after.rotation(bone);
        EXPECT_GT(std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w), 0.98F);
    }
    EXPECT_NEAR(after.hips().y, before.hips().y, 0.05F);
}

TEST_F(CrowdTest, PeopleMayComeAndGo) {
    for (std::uint64_t frame = 0; frame < 300; ++frame) {
        std::vector<Crowd::Person> people;
        for (std::uint64_t id = 0; id < frame % 7; ++id) {
            people.push_back(person(1 + (id * 5 + frame) % 11, {static_cast<float>(id), 0.0F, 30.0F}));
        }
        crowd_.advance(people, kViewer, ground_, kFrameSeconds);
        for (std::size_t i = 0; i < people.size(); ++i) {
            EXPECT_GT(crowd_.pose(i).hips().y, 0.8F);
        }
    }
}

TEST_F(CrowdTest, WhoComesIntoViewMovesAsIfSeenAllAlong) {
    Crowd seen;
    for (int frame = 0; frame < 400; ++frame) {
        auto walker = person(1, {0.0F, 0.0F, 30.0F - static_cast<float>(frame) * 1.4F * kFrameSeconds});
        seen.advance(std::array{walker}, kViewer, ground_, kFrameSeconds);
        walker.is_in_view = frame > 300;
        crowd_.advance(std::array{walker}, kViewer, ground_, kFrameSeconds);
        if (walker.is_in_view) {
            EXPECT_NEAR(crowd_.pose(0).hips().y, seen.pose(0).hips().y, 0.06F) << frame;
        }
    }
}

TEST_F(CrowdTest, PeopleOutOfViewMoveOnlyNowAndThen) {
    int moved = 0;
    auto last = avatar::BodyPose{};
    for (int frame = 0; frame < 900; ++frame) {
        auto walker = person(1, {0.0F, 0.0F, 30.0F - static_cast<float>(frame) * 1.4F * kFrameSeconds});
        walker.is_in_view = false;
        crowd_.advance(std::array{walker}, kViewer, ground_, kFrameSeconds);
        moved += crowd_.pose(0) == last ? 0 : 1;
        last = crowd_.pose(0);
    }
    EXPECT_NEAR(moved, 100, 12);
}

}  // namespace
}  // namespace vw::client
