#include <VWClientCore/Body/ActedBody.hpp>
#include <VWShared/Avatar/PoseWire.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <set>

namespace vw::client {
namespace {

using Act = ActedBody::Act;

constexpr float kFrame = 1.0F / 60.0F;

TEST(ActedBodyTest, DoesAllThereIsToDoInAFewMinutes) {
    ActedBody somebody{3};
    std::set<Act> seen;
    for (int frame = 0; frame < 60 * 300; ++frame) {
        somebody.advance(kFrame);
        seen.insert(somebody.act());
    }
    EXPECT_EQ(seen.size(), ActedBody::kActs);
}

TEST(ActedBodyTest, NeverDoesWhatOthersWouldRefuse) {
    for (std::uint64_t person = 0; person < 8; ++person) {
        ActedBody somebody{person};
        for (int frame = 0; frame < 60 * 60; ++frame) {
            somebody.advance(kFrame);
            ASSERT_TRUE(avatar::PoseWire::read(avatar::PoseWire::write(0, somebody.body(0.0F)))) << person << " " << frame;
        }
    }
}

TEST(ActedBodyTest, HandMovesSmoothlyWhileItIsThere) {
    ActedBody somebody{5};
    auto last = somebody.body(0.0F);
    for (int frame = 0; frame < 60 * 120; ++frame) {
        somebody.advance(kFrame);
        const auto now = somebody.body(0.0F);
        if (now.right && last.right) {
            const auto way = now.right->wrist - last.right->wrist;
            EXPECT_LT(std::sqrt(way.x * way.x + way.y * way.y + way.z * way.z), 0.12F) << frame;
        }
        last = now;
    }
}

}  // namespace
}  // namespace vw::client
