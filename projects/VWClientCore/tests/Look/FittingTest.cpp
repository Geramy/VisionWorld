#include <VWClientCore/Look/Fitting.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlider;

std::shared_ptr<const AvatarLook> tall(float amount) {
    AvatarLook look;
    look.set_slider(LookSlider::Height, amount);
    return std::make_shared<const AvatarLook>(look);
}

std::shared_ptr<const float> measure(const AvatarLook& look) {
    return std::make_shared<const float>(look.slider(LookSlider::Height));
}

TEST(FittingTest, MakesWhatIsWantedOnce) {
    Fitting<float> fitting;
    EXPECT_EQ(fitting.made(), nullptr);
    ASSERT_TRUE(fitting.want(tall(1.0F)));
    EXPECT_FALSE(fitting.want(tall(1.0F))) << "somebody is on it";
    fitting.work(measure);
    ASSERT_NE(fitting.made(), nullptr);
    EXPECT_FLOAT_EQ(*fitting.made(), 1.0F);
    EXPECT_FALSE(fitting.want(tall(1.0F)));
    EXPECT_TRUE(fitting.want(tall(0.0F)));
}

TEST(FittingTest, SkipsWhatNobodyWantsAnyMore) {
    Fitting<float> fitting;
    ASSERT_TRUE(fitting.want(tall(1.0F)));
    std::vector<float> made;
    fitting.work([&](const AvatarLook& look) {
        if (made.empty()) {
            EXPECT_FALSE(fitting.want(tall(0.5F)));
            EXPECT_FALSE(fitting.want(tall(-1.0F)));
        } else {
            EXPECT_FLOAT_EQ(*fitting.made(), 1.0F) << "they keep the last one until then";
        }
        made.push_back(look.slider(LookSlider::Height));
        return measure(look);
    });
    EXPECT_EQ(made, (std::vector{1.0F, -1.0F}));
    EXPECT_FLOAT_EQ(*fitting.made(), -1.0F);
}

}  // namespace
}  // namespace vw::client
