#include <VWClientCore/Names/NameShelf.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(NameShelfTest, DrawsEachNameOnce) {
    NameShelf shelf{2, 3};
    shelf.begin_frame();
    EXPECT_FALSE(shelf.find("Ada"));
    const auto ada = shelf.put("Ada");
    ASSERT_TRUE(ada);
    EXPECT_EQ(shelf.find("Ada"), ada);

    const auto grace = shelf.put("Grace");
    ASSERT_TRUE(grace);
    EXPECT_NE(grace, ada);
}

TEST(NameShelfTest, KeepsWhatTheGraphicsChipMayStillRead) {
    NameShelf shelf{2, 3};
    shelf.begin_frame();
    const auto ada = shelf.put("Ada");
    static_cast<void>(shelf.put("Grace"));
    for (int frame = 0; frame < 3; ++frame) {
        shelf.begin_frame();
        EXPECT_TRUE(shelf.find("Grace"));
        EXPECT_FALSE(shelf.put("Alan"));
    }

    shelf.begin_frame();
    EXPECT_EQ(shelf.put("Alan"), ada);
    EXPECT_FALSE(shelf.find("Ada"));
    EXPECT_TRUE(shelf.find("Grace"));
}

}  // namespace
}  // namespace vw::client
