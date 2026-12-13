#include <VWBot/Crowd/Bot.hpp>

#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <deque>
#include <limits>
#include <list>
#include <map>
#include <optional>
#include <random>
#include <string>

namespace vw::bot {
namespace {

using namespace std::chrono_literals;

constexpr PeerId kServer{1000};
constexpr PeerId kViewer{900};
constexpr std::uint32_t kBots = 20;
constexpr auto kStep = 33'333us;
constexpr auto kFrame = 11'111us;
constexpr auto kPoll = 16'667us;
/// Whoever is far away is told of so seldom that they are shown more than a second late.
constexpr std::size_t kShownSteps = 60;
/// In one step of a bot.
constexpr float kWalkingMetres = 0.01F;

/// Twenty bots on a real server, and a headset that hears of them in batches as over Wi-Fi.
class WatchedCrowd {
public:
    struct Seen {
        int steps_back = 0;
        float furthest_back = 0.0F;
        float longest_step = 0.0F;
        std::uint32_t corrections = 0;
        std::size_t people = 0;
    };

    explicit WatchedCrowd(const std::string& hands) {
        for (std::uint32_t number = 0; number < kBots; ++number) {
            bots_.emplace_back(network_.attach(PeerId{number + 1}), kServer, "bot " + std::to_string(number),
                               AnyBehaviour::named("wander", number), now_, FriendMaker{}, SmallTalk{},
                               HandActor::named(hands, number));
        }
    }

    Seen watch(std::chrono::seconds time, bool in_batches) {
        for (const auto ends_at = now_ + time; now_ < ends_at; now_ += 1ms) {
            if (now_ >= next_server_step_) {
                next_server_step_ = std::max(next_server_step_ + kStep, now_ - kStep);
                world_.land().maker().finish();
                world_.step(now_);
            }
            if (now_ >= next_bot_step_) {
                // A program of its own, which wakes up a little early or late.
                next_bot_step_ = now_ + kStep + std::chrono::microseconds{static_cast<int>(4000 * chance()) - 2000};
                step_bots();
            }
            if (now_ >= next_poll_) {
                next_poll_ += kPoll;
                next_poll_ = std::max(next_poll_, now_);
                poll(in_batches);
            }
            if (now_ >= next_frame_) {
                next_frame_ = std::max(next_frame_ + kFrame, now_);
                draw();
            }
        }
        for (const auto& bot : bots_) {
            seen_.corrections += bot.client().correction_count();
        }
        return seen_;
    }

private:
    double chance() { return static_cast<double>(random_()) / static_cast<double>(std::mt19937::max()); }

    void step_bots() {
        for (auto& bot : bots_) {
            bot.step(now_);
            if (const auto& own = bot.client().own()) {
                const auto [last, is_new] = places_.try_emplace(bot.client().player(), own->position());
                auto& ways = ways_[bot.client().player()];
                ways.push_back(offset_between(last->second, own->position()));
                last->second = own->position();
                if (ways.size() > kShownSteps) {
                    ways.pop_front();
                }
            }
        }
    }

    void poll(bool in_batches) {
        if (in_batches && now_ >= silent_until_ + pause_) {
            silent_until_ = now_ + std::chrono::milliseconds{100 + static_cast<int>(66 * chance())};
            pause_ = std::chrono::milliseconds{1000 + static_cast<int>(4000 * chance())};
        }
        if (now_ < silent_until_) {
            return;
        }
        if (const auto snapshot = visit_.receive([this] { return now_; })) {
            start_ = snapshot->start;
            motion_.add(*snapshot, client::Scene{*start_});
        }
        if (start_ && ++polls_ % 2 == 0) {
            visit_.stand({.place = *start_}, 1.0F / 30.0F, static_cast<std::uint32_t>(polls_) * 17U);
        }
    }

    void draw() {
        motion_.advance(std::chrono::duration<float>(kFrame).count());
        seen_.people = std::max(seen_.people, motion_.poses().size());
        for (const auto& pose : motion_.poses()) {
            const auto last = last_.find(pose.player);
            if (last != last_.end() && now_ > TimePoint{1010s}) {
                const wire::Vec3 step{pose.offset.x() - last->second.x(), 0, pose.offset.z() - last->second.z()};
                const auto& ways = ways_[pose.player];
                const auto back = metres_back(step, ways);
                // Those who stand and talk sway a little, as news of their head comes less often.
                const bool walks = std::ranges::all_of(
                    ways, [](const wire::Vec3& way) { return std::hypot(way.x(), way.z()) > kWalkingMetres; });
                seen_.steps_back += back > (walks ? 0.001F : 0.005F) ? 1 : 0;
                seen_.furthest_back = std::max(seen_.furthest_back, back);
                seen_.longest_step = std::max(seen_.longest_step, std::hypot(step.x(), step.z()));
            }
            last_.insert_or_assign(pose.player, pose.offset);
        }
    }

    /// How far a step goes against every way that they took lately.
    static float metres_back(const wire::Vec3& step, const std::deque<wire::Vec3>& ways) {
        auto back = std::numeric_limits<float>::infinity();
        for (const auto& way : ways) {
            const auto speed = std::hypot(way.x(), way.z());
            if (speed > 0.001F) {
                back = std::min(back, -(step.x() * way.x() + step.z() * way.z()) / speed);
            }
        }
        return std::isinf(back) ? 0.0F : back;
    }

    std::mt19937 random_{4};
    TimePoint now_{1000s};
    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    server::WorldServer<net::LoopbackTransport> world_{transport_, {.checks_height = true}};
    std::list<Bot<net::LoopbackTransport>> bots_;
    net::LoopbackTransport viewer_ = network_.attach(kViewer);
    std::uint32_t visits_ = 0;
    client::WorldVisit<net::LoopbackTransport> visit_{viewer_, kServer, visits_, "Viewer"};
    client::AvatarMotion motion_;
    std::optional<wire::WorldPosition> start_;
    std::map<PlayerId, std::deque<wire::Vec3>> ways_;
    std::map<PlayerId, wire::WorldPosition> places_;
    std::map<PlayerId, wire::Vec3> last_;
    TimePoint next_server_step_{now_};
    TimePoint next_bot_step_{now_};
    TimePoint next_poll_{now_};
    TimePoint next_frame_{now_};
    TimePoint silent_until_{now_};
    std::chrono::milliseconds pause_{2000};
    int polls_ = 0;
    Seen seen_;
};

TEST(WatchedCrowdTest, NobodyIsShownGoingBack) {
    for (const auto* hands : {"off", "mixed"}) {
        for (const bool in_batches : {false, true}) {
            const auto seen = WatchedCrowd{hands}.watch(90s, in_batches);
            EXPECT_EQ(seen.people, kBots);
            EXPECT_EQ(seen.steps_back, 0)
                << "hands " << hands << (in_batches ? ", in batches" : "") << ", up to "
                << seen.furthest_back * 1000.0F << " mm, longest step " << seen.longest_step * 1000.0F
                << " mm, corrections " << seen.corrections;
        }
    }
}

}  // namespace
}  // namespace vw::bot
