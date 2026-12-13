#include "LandTown.hpp"

namespace vw::server {
namespace {

using namespace land;

/// Ann has the city 3, 4 and lets nobody into the parcel in its lowest corner, which is
/// 64 m wide.
class BordersTest : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        ASSERT_TRUE(enter(kAnn));
        ASSERT_TRUE(enter(kBob));
        const auto city = claim(kAnn, kCities.at(3, 4));
        parcel_ = AreaId{ask(kAnn, SplitArea{city, TileSet::rectangle({0, 0}, 4, 4)}).made()};
        ASSERT_FALSE(ask(kAnn, GiveRight{parcel_, Everyone{}, {}}).refusal());
        inside_ = ground_at(3, 4, 60, 8);
        outside_ = ground_at(3, 4, 68, 8);
    }

    AreaId parcel_{};
    wire::WorldPosition inside_;
    wire::WorldPosition outside_;
};

TEST_F(BordersTest, OnlyThoseWhoAreLetInGoIn) {
    EXPECT_TRUE(desk_->may_go(kAnn, outside_, inside_, ground_));
    EXPECT_FALSE(desk_->may_go(kBob, outside_, inside_, ground_));
    EXPECT_FALSE(ask(kAnn, GiveRight{parcel_, person(kBob), {{Action::Enter}, {}}}).refusal());
    EXPECT_TRUE(desk_->may_go(kBob, outside_, inside_, ground_));
    EXPECT_FALSE(ask(kAnn, BanPerson{parcel_, person(kBob), {}}).refusal());
    EXPECT_FALSE(desk_->may_go(kBob, outside_, inside_, ground_));
}

TEST_F(BordersTest, TheSkyIsOpen) {
    const auto high = CityLimits{}.highest_build_metres + 1.0F;
    EXPECT_TRUE(desk_->may_go(kBob, outside_, moved_by(inside_, {0, high, 0}), ground_));
    EXPECT_FALSE(desk_->may_go(kBob, moved_by(inside_, {0, high, 0}), inside_, ground_))
        << "coming down is going in";
}

TEST_F(BordersTest, AClosedDoorIsMentionedOnceInAWhile) {
    for (int i = 0; i < 10; ++i) {
        EXPECT_FALSE(desk_->may_go(kBob, outside_, inside_, ground_));
        step();
    }
    EXPECT_EQ(heard(kBob).refusals, std::vector{parcel_});
    step(std::chrono::seconds{3});
    EXPECT_FALSE(desk_->may_go(kBob, outside_, inside_, ground_));
    step();
    EXPECT_EQ(heard(kBob).refusals.size(), 2U);
}

TEST_F(BordersTest, WhoeverMayNoLongerBeThereCanWalkOutAndIsPutOutInTheEnd) {
    stand(kBob, inside_);
    EXPECT_TRUE(step().put_out.empty());
    EXPECT_EQ(heard(kBob).refusals, std::vector{parcel_});
    EXPECT_TRUE(desk_->may_go(kBob, inside_, moved_by(inside_, {-1, 0, 0}), ground_));
    EXPECT_TRUE(step(rules_.time_to_leave - std::chrono::seconds{1}).put_out.empty());

    const auto orders = step(std::chrono::seconds{1});
    ASSERT_EQ(orders.put_out.size(), 1U);
    EXPECT_EQ(orders.put_out.front().peer, kBob);
    ASSERT_TRUE(orders.put_out.front().to);
    EXPECT_TRUE(desk_->may_enter(kBob, *orders.put_out.front().to, ground_));
    EXPECT_LT(length(offset_between(inside_, *orders.put_out.front().to)), 64.0F);

    stand(kBob, outside_);
    step();
    stand(kBob, inside_);
    EXPECT_TRUE(step(std::chrono::seconds{1}).put_out.empty()) << "the time starts again";
}

}  // namespace
}  // namespace vw::server
