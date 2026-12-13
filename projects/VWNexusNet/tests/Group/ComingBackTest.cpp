#include "RunningServer.hpp"
#include "TestWorld.hpp"

#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>

#include <algorithm>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace vw::nexus {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::chrono::seconds kLongest{3};

/// One app that goes into the world again and again.
class ComingBackTest : public test::TestWorld {
protected:
    NexusTransport open_world() {
        // Only who has a place gets a certificate.
        const auto& client = world_.session.join();
        const auto certificate =
            keeper_.answer({KeeperRequest::Wish::WorldCertificate, world_.key().bytes()});
        return NexusTransport::listen(client, WorldDoor::kWorldPort, 4,
                                      std::make_shared<WorldBadge>(world_.identity, certificate));
    }

    void expect_back() {
        steps_.clear();
        const auto began = Clock::now();
        EXPECT_EQ(door_.open().peer_count(), 1U);
        EXPECT_LT(Clock::now() - began, kLongest);
    }
    [[nodiscard]] bool has_joined_anew() const {
        return std::ranges::find(steps_, "Joined the Nexus network") != steps_.end();
    }

    static constexpr std::chrono::milliseconds kStandstill{2'900};

    /// What the tunnel sends is lost until it gets new sockets, as after a greeting that failed.
    void take(std::string_view step) {
        steps_.emplace_back(step);
        if (step == "Asking a world server" && std::exchange(loses_question_, false)) {
            door_.sleep();
        } else if (step == "Waking the tunnel" && !loses_question_ &&
                   std::exchange(stands_still_, false)) {
            std::this_thread::sleep_for(kStandstill);
        }
    }

    bool loses_question_ = false;
    /// At the second waking of the tunnel, so in the middle of a try.
    bool stands_still_ = false;
    lnsdk::Identity key_ = somebody();
    CodeDesk desk_{[this] {
                       return std::optional{keeper_.answer({KeeperRequest::Wish::PlayerCode})};
                   },
                   {}};
    DeskServer server_{desk_,
                       key_,
                       keeper_.answer({KeeperRequest::Wish::DeskCertificate, key_.public_key()}),
                       {"127.0.0.1", 0},
                       {}};
    std::vector<std::string> steps_;
    WorldDoor door_{network_.settings(),
                    {"127.0.0.1", server_.port(), owner_.key()},
                    {somebody(), "app", directory_ / "app.json", 0, {}, false, false,
                     [this](std::string_view step) { take(step); }}};
};

TEST_F(ComingBackTest, GoesStraightToTheServerThatItKnows) {
    auto world = open_world();
    const test::RunningServer serving{world};
    static_cast<void>(door_.open());
    expect_back();
    EXPECT_EQ(steps_, (std::vector<std::string>{"Waking the tunnel", "Asking a world server",
                                                "A world server answered"}));
}

TEST_F(ComingBackTest, NeedsNobodyToSayThatItIsAwake) {
    auto world = open_world();
    const test::RunningServer serving{world};
    static_cast<void>(door_.open());
    for (int i = 0; i < 3; ++i) {
        door_.sleep();
        expect_back();
        EXPECT_FALSE(has_joined_anew());
    }
}

// Longer than any of these takes, and shorter than a whole try that nobody answers.
TEST_F(ComingBackTest, AsksAgainSoonWhenTheFirstQuestionIsLost) {
    constexpr std::chrono::milliseconds kSoon{1'600};
    auto world = open_world();
    const test::RunningServer serving{world};
    static_cast<void>(door_.open());
    for (int i = 0; i < 3; ++i) {
        loses_question_ = true;
        const auto began = Clock::now();
        expect_back();
        EXPECT_LT(Clock::now() - began, kSoon);
        EXPECT_FALSE(has_joined_anew());
    }
}

TEST_F(ComingBackTest, FallsAsleepAgainOnTheWayBack) {
    auto world = open_world();
    const test::RunningServer serving{world};
    static_cast<void>(door_.open());
    steps_.clear();
    loses_question_ = true;
    stands_still_ = true;
    const auto began = Clock::now();
    EXPECT_EQ(door_.open().peer_count(), 1U);
    EXPECT_LT(Clock::now() - began, kStandstill + kLongest);
    EXPECT_FALSE(has_joined_anew());
}

TEST_F(ComingBackTest, JoinsAnewWhenTheServerStaysSilent) {
    auto world = open_world();
    std::optional<test::RunningServer> serving{std::in_place, world};
    static_cast<void>(door_.open());
    serving.reset();
    EXPECT_THROW(static_cast<void>(door_.open()), std::runtime_error);
    EXPECT_TRUE(has_joined_anew());
    serving.emplace(world);
    expect_back();
}

}  // namespace
}  // namespace vw::nexus
