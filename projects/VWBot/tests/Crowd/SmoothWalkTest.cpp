#include <VWBot/Crowd/Bot.hpp>

#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <list>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace vw::bot {
namespace {

constexpr PeerId kServer{1000};
constexpr auto kStep = std::chrono::milliseconds{33};
constexpr auto kSeconds = std::chrono::duration<float>(kStep).count();

/// How a bot moved from one step to the next.
struct Pace {
    wire::WorldPosition place;
    float x = 0.0F;
    float z = 0.0F;
};

/// How far it turned, in radians. Nothing for someone who hardly moves.
float turn_between(const Pace& a, const Pace& b) {
    if (std::min(std::hypot(a.x, a.z), std::hypot(b.x, b.z)) < 0.3F) {
        return 0.0F;
    }
    return std::abs(std::remainder(std::atan2(b.z, b.x) - std::atan2(a.z, a.x),
                                   2.0F * std::numbers::pi_v<float>));
}

TEST(SmoothWalkTest, ACrowdChangesSpeedAndDirectionLittleByLittle) {
    net::LoopbackNetwork network;
    auto transport = network.attach(kServer);
    server::WorldServer<net::LoopbackTransport> world{transport, {.checks_height = true}};
    std::list<Bot<net::LoopbackTransport>> bots;
    TimePoint now{};
    for (std::uint32_t number = 0; number < 20; ++number) {
        bots.emplace_back(network.attach(PeerId{number + 1}), kServer, "bot " + std::to_string(number),
                          AnyBehaviour::named("mixed", number), now);
    }
    std::vector<std::optional<Pace>> paces(bots.size());
    auto biggest_change = 0.0F;
    auto biggest_turn = 0.0F;
    auto walked = 0.0F;
    for (const auto ends_at = now + std::chrono::seconds{30}; now < ends_at; now += kStep) {
        world.land().generator().finish();
        world.step(now);
        auto pace = paces.begin();
        for (auto& bot : bots) {
            bot.step(now);
            auto& last = *pace++;
            const auto& own = bot.client().own();
            if (!own) {
                continue;
            }
            if (last) {
                const auto step = offset_between(last->place, own->position());
                const Pace pace_now{own->position(), step.x() / kSeconds, step.z() / kSeconds};
                biggest_change = std::max(biggest_change, std::hypot(pace_now.x - last->x,
                                                                     pace_now.z - last->z));
                biggest_turn = std::max(biggest_turn, turn_between(*last, pace_now));
                walked += std::hypot(step.x(), step.z());
                last = pace_now;
            } else {
                last = {own->position()};
            }
        }
    }
    EXPECT_LT(biggest_change, 0.15F) << "metres a second, from one step to the next";
    EXPECT_LT(biggest_turn, 0.12F) << "radians, from one step to the next";
    EXPECT_GT(walked, 500.0F);
}

}  // namespace
}  // namespace vw::bot
