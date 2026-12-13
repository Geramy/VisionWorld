#include <VWClientCore/Look/LookWords.hpp>
#include <VWClientCore/Look/SliderGroup.hpp>

#include <gtest/gtest.h>

#include <array>
#include <set>
#include <string>

namespace vw::client {
namespace {

using avatar::LookSlider;
using avatar::Skeleton;

TEST(SliderGroupTest, EverySliderIsFoundOnceAndHasWords) {
    std::vector<LookSlider> all;
    for (std::size_t i = 0; i < Skeleton::kSliders.size(); ++i) {
        all.push_back(Skeleton::kSliders.id_at(i));
    }
    std::set<LookSlider> found;
    std::set<std::string> titles;
    for (const auto& group : SliderGroup::of(all)) {
        for (const auto slider : group.sliders) {
            EXPECT_TRUE(found.insert(slider).second) << Skeleton::kSliders.name_of(slider);
            EXPECT_TRUE(titles.insert(LookWords::title(slider)).second) << LookWords::title(slider);
            EXPECT_FALSE(Skeleton::kSliders[slider].low.empty());
            EXPECT_FALSE(Skeleton::kSliders[slider].high.empty());
        }
    }
    EXPECT_EQ(found.size(), all.size());
    EXPECT_FALSE(titles.contains(""));
}

TEST(SliderGroupTest, LeavesOutWhatDoesNothing) {
    const auto groups = SliderGroup::of(std::array{LookSlider::EarSize, LookSlider::Height});
    ASSERT_EQ(groups.size(), 2U);
    EXPECT_EQ(groups[0].sliders, std::vector{LookSlider::Height});
    EXPECT_FALSE(groups[0].is_of_face);
    EXPECT_TRUE(groups[1].is_of_face);
    EXPECT_EQ(groups[1].sliders, std::vector{LookSlider::EarSize});
    EXPECT_TRUE(SliderGroup::of({}).empty());
}

}  // namespace
}  // namespace vw::client
