#include <VWScanCore/Guidance/ViewRing.hpp>

#include <gtest/gtest.h>

namespace vw::scan {
namespace {

using avatar::Vector3;

constexpr Vector3 kMiddle{2.0F, 0.5F, -1.0F};

TEST(ViewRingTest, EveryMarkerStandsInItsOwnPlace) {
    ViewRing ring{kMiddle, 1.2F};
    for (std::size_t height = 0; height < ViewRing::kHeights; ++height) {
        for (std::size_t direction = 0; direction < ViewRing::kDirections; ++direction) {
            const ViewRing::Place place{height, direction};
            EXPECT_EQ(ring.place_of(ring.marker(place)), place);
            EXPECT_TRUE(ring.add_picture(ring.marker(place)));
            EXPECT_FALSE(ring.add_picture(ring.marker(place)));
        }
    }
    EXPECT_TRUE(ring.is_complete());
    EXPECT_FALSE(ring.nearest_missing(kMiddle));
}

TEST(ViewRingTest, LeadsToTheNextGap) {
    ViewRing ring{kMiddle, 1.2F};
    const ViewRing::Place here{1, 4};
    EXPECT_EQ(ring.nearest_missing(ring.marker(here)), here);
    ring.add_picture(ring.marker(here));
    const auto next = ring.nearest_missing(ring.marker(here));
    ASSERT_TRUE(next);
    EXPECT_NE(*next, here);
    EXPECT_EQ(ring.covered(), 1U);
}

TEST(ViewRingTest, DoesNotCountPicturesWithoutASide) {
    ViewRing ring{kMiddle, 1.2F};
    EXPECT_FALSE(ring.add_picture(kMiddle));
    EXPECT_FALSE(ring.add_picture(kMiddle + Vector3{0.01F, 2.0F, 0.0F}));
    EXPECT_FALSE(ring.add_picture(kMiddle - Vector3{0.01F, 2.0F, 0.0F}));
    EXPECT_EQ(ring.covered(), 0U);
}

}  // namespace
}  // namespace vw::scan
