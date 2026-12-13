#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace vw::physics::test {
namespace {

/// Writes down every event with every bit of it, in the order of hearing.
class Diary : public IListener<Diary> {
public:
    static constexpr PartId kId{90};
    [[nodiscard]] const std::vector<std::uint64_t>& lines() const { return lines_; }

private:
    friend class IListener<Diary>;
    void do_hear(const TouchBegan& event) { write(1, event.a, event.b); }
    void do_hear(const TouchEnded& event) { write(2, event.a, event.b); }
    void do_hear(const FellAsleep& event) { write(3, event.body, {}); }
    void do_hear(const WokeUp& event) { write(4, event.body, {}); }
    void do_hear(const Hit& event) {
        write(5, event.a, event.b);
        for (const auto steps : {event.at.x, event.at.y, event.at.z}) {
            lines_.push_back(static_cast<std::uint64_t>(steps));
        }
        for (const auto part : {event.direction.x, event.direction.y, event.direction.z,
                                event.speed, event.strength}) {
            lines_.push_back(std::bit_cast<std::uint32_t>(part));
        }
    }
    void write(std::uint64_t what, const BodyCard& a, const BodyCard& b) {
        lines_.push_back(what);
        lines_.push_back(static_cast<std::uint64_t>(a.body) << 32U |
                         static_cast<std::uint64_t>(b.body));
    }

    std::vector<std::uint64_t> lines_;
};

struct Story {
    std::vector<std::uint64_t> lines;
    std::uint64_t world = 0;
};

/// So many things that there are several pieces for the threads, also of those awake.
[[nodiscard]] Story story(unsigned threads) {
    constexpr std::uint32_t kCount = 1'500;
    constexpr int kSteps = 240;
    auto world = world_with(Waves{3.0}, Settings{}, threads, Diary{});
    drop(world, kCount, 4.0);
    for (int i = 0; i < kSteps; ++i) {
        world.step();
        if (i == kSteps / 2) {
            world.push(BodyId{7}, {0.0F, 4'000.0F, 0.0F});
            world.remove(BodyId{70});
        }
    }
    return {world.part<Diary>().lines(), Fingerprint::of(world, kCount)};
}

TEST(EventOrderTest, ThreadsChangeNeitherEventsNorTheirOrder) {
    const auto alone = story(1);
    const auto together = story(6);
    EXPECT_GT(alone.lines.size(), 5'000U);
    EXPECT_EQ(alone.world, together.world);
    EXPECT_TRUE(alone.lines == together.lines);
}

}  // namespace
}  // namespace vw::physics::test
