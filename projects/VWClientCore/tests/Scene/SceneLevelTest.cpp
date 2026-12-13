#include "SceneFixture.hpp"

namespace vw::client {
namespace {

class SceneLevelTest : public SceneFixture {
protected:
    SceneLevelTest() { (void)list_.models().add(kBall); }

    /// The level of a ball whose surface is that far away.
    std::uint32_t level_at(float metres) {
        const wire::WorldPosition origin{0, 0, wire::Vec3{0, 0, 500.0F + metres + kRadius}};
        (void)look(view(origin));
        return list_.groups().empty() ? ~0U : list_.groups().front().level;
    }
    void put_ball() { list_.fill(list_.add(), {0, 0, wire::Vec3{0, 0, 500.0F}}, std::vector{at(0, 0, 0)}); }

    static constexpr float kRadius = 0.866'026F;
    /// 1950 * sqrt(3.14 / 960 / 2 / 8): here the finest triangles cover 8 pixels.
    static constexpr float kFirstEdge = 27.88F;
};

TEST_F(SceneLevelTest, TrianglesStayLargeEnough) {
    put_ball();
    EXPECT_EQ(level_at(5), 0U);
    EXPECT_EQ(level_at(40), 1U);
    EXPECT_EQ(level_at(300), 2U) << "there is none after the last";
    EXPECT_EQ(level_at(5), 0U);
}

TEST_F(SceneLevelTest, NothingFlickersAtAnEdge) {
    put_ball();
    EXPECT_EQ(level_at(kFirstEdge * 0.99F), 0U);
    for (int i = 0; i < 20; ++i) {
        EXPECT_EQ(level_at(kFirstEdge * (i % 2 == 0 ? 1.05F : 0.95F)), 0U);
    }
    EXPECT_EQ(level_at(kFirstEdge * 1.1F), 1U);
    for (int i = 0; i < 20; ++i) {
        EXPECT_EQ(level_at(kFirstEdge * (i % 2 == 0 ? 0.95F : 1.05F)), 1U);
    }
    EXPECT_EQ(level_at(kFirstEdge * 0.9F), 0U);
}

TEST_F(SceneLevelTest, SomethingLargeIsFineFromFurtherAway) {
    auto large = at(0, 0, -100);
    large.size = {10, 10, 10};
    const std::vector things{at(1, 0, -100), large};
    list_.fill(list_.add(), {}, things);
    (void)look();
    ASSERT_EQ(list_.groups().size(), 2U);
    EXPECT_EQ(list_.groups()[0], (SceneGroup{.model = 0, .level = 0, .first = 0, .count = 1}));
    EXPECT_EQ(list_.groups()[1], (SceneGroup{.model = 0, .level = 2, .first = 1, .count = 1}));
}

}  // namespace
}  // namespace vw::client
