#include <VWClientCore/Names/TagLook.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(TagLookTest, FadesWithDistance) {
    EXPECT_FLOAT_EQ(TagLook::at(3.0F, 1.0F).opacity, 1.0F);
    EXPECT_FLOAT_EQ(TagLook::at(20.0F, 1.0F).opacity, 0.5F);
    EXPECT_FLOAT_EQ(TagLook::at(TagLook::kMaxMetres, 1.0F).opacity, 0.0F);
    EXPECT_FLOAT_EQ(TagLook::at(500.0F, 1.0F).opacity, 0.0F);
    EXPECT_FLOAT_EQ(TagLook::at(0.1F, 1.0F).opacity, 0.0F);
}

TEST(TagLookTest, StaysReadableFarAway) {
    const auto near = TagLook::at(4.0F, 1.0F);
    EXPECT_FLOAT_EQ(near.height_metres, TagLook::at(6.0F, 1.0F).height_metres);
    EXPECT_FLOAT_EQ(TagLook::at(20.0F, 1.0F).height_metres,
                    2.0F * TagLook::at(10.0F, 1.0F).height_metres);
    EXPECT_FLOAT_EQ(TagLook::at(40.0F, 10.0F).height_metres, 10.0F * near.height_metres);
}

TEST(TagLookTest, LooksNoLargerCloseByThanFromFourMetres) {
    const auto seen_from = [](float metres) {
        return TagLook::at(metres, 1.0F).height_metres / metres;
    };
    EXPECT_FLOAT_EQ(seen_from(1.0F), seen_from(4.0F));
    EXPECT_FLOAT_EQ(seen_from(1.5F), seen_from(4.0F));
    EXPECT_GT(seen_from(4.0F), seen_from(5.0F));
}

}  // namespace
}  // namespace vw::client
