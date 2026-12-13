#pragma once

#include <VWBot/Behaviours/AnyBehaviour.hpp>
#include <VWBot/Chat/SmallTalk.hpp>
#include <VWBot/Crowd/BotReport.hpp>
#include <VWBot/Crowd/Dresser.hpp>
#include <VWBot/Crowd/ElbowRoom.hpp>
#include <VWBot/Crowd/Gait.hpp>
#include <VWBot/Crowd/HandActor.hpp>
#include <VWBot/Crowd/Showcase.hpp>
#include <VWBot/Friends/FriendMaker.hpp>
#include <VWBot/Land/LandCheck.hpp>
#include <VWBot/Things/ThingArrival.hpp>
#include <VWBot/Voice/Echo.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Movement/StandingHeight.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// A player without a headset.
template <typename Transport>
class Bot {
public:
    Bot(Transport transport, PeerId server, std::string name, AnyBehaviour behaviour, TimePoint now,
        FriendMaker friends = FriendMaker{}, SmallTalk talk = SmallTalk{},
        HandActor hands = HandActor{}, std::chrono::seconds echo_after = {},
        Dresser dresser = Dresser{})
        : transport_(std::move(transport)),
          client_(transport_, server),
          name_(std::move(name)),
          behaviour_(std::move(behaviour)),
          friends_(std::move(friends)),
          talk_(std::move(talk)),
          hands_(std::move(hands)),
          echo_(echo_after),
          dresser_(std::move(dresser)),
          started_at_(now),
          last_step_at_(now) {
        client_.join(name_);
    }

    Bot(const Bot&) = delete;
    Bot& operator=(const Bot&) = delete;

    void step(TimePoint now) {
        step([now] { return now; });
    }
    template <std::invocable Clock>
    void step(const Clock& clock) {
        const TimePoint now = clock();
        const auto seconds = std::chrono::duration<float>(now - last_step_at_).count();
        last_step_at_ = now;

        const auto was_joined = client_.is_joined();
        client_.receive(clock);
        if (!client_.is_joined()) {
            return;
        }
        if (!was_joined) {
            joined_at_ = now;
            const auto& arrived = client_.own()->position();
            middle_ = behaviour_.is_around_start() ? Showcase::middle(arrived) : arrived;
        }
        things_.note(client_.known().things, std::chrono::duration<double>(now - joined_at_).count(),
                     transport_.received_bytes());
        dresser_.run(client_);
        friends_.run(client_, now);
        talk_.run(client_, now);
        echo_.run(client_, now);
        most_others_seen_ = std::max(most_others_seen_, client_.others().in_view().size());
        total_age_ticks_ += client_.others().average_age_ticks();
        ++steps_in_world_;
        if (!first_tick_ && client_.update_count() > 0) {
            first_tick_ = client_.newest_tick();
        }
        const auto running = std::chrono::duration_cast<std::chrono::milliseconds>(now - started_at_);
        const auto client_time_ms = static_cast<std::uint32_t>(running.count());
        const auto offset = along_the_ground(next_step(seconds), seconds);
        const bool is_walking = std::hypot(offset.x(), offset.z()) > kStandingMetresPerSecond * seconds;
        const auto yaw = client_.own()->yaw() + (is_walking ? 0.0F : turn_by(seconds));
        const auto leaned = hands_.step(yaw, is_walking, seconds);
        client_.move_by({offset.x() + leaned.x(), offset.y(), offset.z() + leaned.z()}, seconds, client_time_ms,
                        is_walking ? std::nullopt : std::optional{yaw});
        if (const auto* body = hands_.news(std::chrono::duration<double>(now - started_at_).count())) {
            client_.hold(*body, client_time_ms);
        }
    }

    void leave() { client_.leave(); }

    [[nodiscard]] const std::string& name() const { return name_; }
    /// Seen from its middle, see IBotBehaviour. Only for a bot that has joined.
    [[nodiscard]] wire::Vec3 from_middle() const { return offset_between(middle_, client_.own()->position()); }

    /// Of the first picture of the world. Empty before that came.
    [[nodiscard]] std::optional<std::uint32_t> first_tick() const { return first_tick_; }

    [[nodiscard]] const client::WorldClient<Transport>& client() const { return client_; }
    [[nodiscard]] client::WorldClient<Transport>& client() { return client_; }
    [[nodiscard]] Transport& transport() { return transport_; }

    [[nodiscard]] BotReport report() const {
        const auto joined = client_.is_joined();
        const std::chrono::duration<double> in_world = joined ? last_step_at_ - joined_at_ : Duration{};
        return {name_,
                behaviour_.breaks_rules(),
                joined,
                in_world.count(),
                0,
                client_.update_count(),
                client_.correction_count(),
                most_others_seen_,
                steps_in_world_ > 0 ? total_age_ticks_ / steps_in_world_ : 0.0,
                transport_.received_bytes(),
                joined ? land_report() : LandReport{},
                0.0,
                0.8,
                things_};
    }

private:
    /// The first land takes a moment to arrive.
    static constexpr std::chrono::seconds kSettlingTime{1};
    /// Cliffs are so steep that climbing one at full speed looks like cheating.
    static constexpr float kClimbMetresPerSecond = 20.0F;
    /// Nobody turns towards where they go as slowly as this.
    static constexpr float kStandingMetresPerSecond = 0.05F;

    /// How far it turns on the spot, in radians.
    [[nodiscard]] float turn_by(float seconds) const {
        const auto wanted = behaviour_.yaw();
        const auto most = Gait::kRadiansPerSecond * seconds;
        return wanted ? std::clamp(std::remainder(*wanted - client_.own()->yaw(), 2.0F * std::numbers::pi_v<float>),
                                   -most, most)
                      : 0.0F;
    }

    [[nodiscard]] wire::Vec3 next_step(float seconds) {
        behaviour_.is_at(from_middle());
        const auto step = behaviour_.step(seconds);
        if (behaviour_.breaks_rules()) {
            return step;
        }
        near_.clear();
        for (const auto& [player, avatar] : client_.others().in_view()) {
            near_.push_back({offset_between(client_.own()->position(), avatar.position()),
                             avatar.velocity()});
        }
        const auto per_second = seconds > 0.0F ? 1.0F / seconds : 0.0F;
        const wire::Vec3 wanted{step.x() * per_second, 0.0F, step.z() * per_second};
        return gait_.towards(elbow_room_.around(wanted, gait_.velocity(), near_), seconds);
    }

    /// How far up a step goes, to the ground or to where a jump takes the bot. Empty
    /// without land.
    [[nodiscard]] std::optional<float> climb_after(const wire::Vec3& offset) const {
        const auto place = moved_by(client_.own()->position(), offset);
        const auto ground = client_.land().height_at(place);
        if (!ground) {
            return std::nullopt;
        }
        return standing_height(*ground, client_.land().water_at(place)) + behaviour_.height() -
               height_of(place);
    }

    /// The step that stays on the ground. Honest bots take shorter ones where it is
    /// steep.
    [[nodiscard]] wire::Vec3 along_the_ground(wire::Vec3 offset, float seconds) {
        auto climb = climb_after(offset);
        const auto highest = kClimbMetresPerSecond * seconds;
        if (climb && std::abs(*climb) > highest && !behaviour_.breaks_rules()) {
            const auto share = highest / std::abs(*climb);
            offset = {offset.x() * share, 0.0F, offset.z() * share};
            climb = climb_after(offset);
        }
        if (!climb && last_step_at_ - joined_at_ > kSettlingTime) {
            ++steps_without_ground_;
        }
        return {offset.x(), climb.value_or(0.0F), offset.z()};
    }

    [[nodiscard]] LandReport land_report() const {
        const auto& land = client_.land();
        return {land.size(), steps_without_ground_, LandCheck::count_gaps(land),
                client_.repeated_land_count(),
                LandCheck::surrounds(land, client_.own()->position()), 0};
    }

    Transport transport_;
    client::WorldClient<Transport> client_;
    std::string name_;
    AnyBehaviour behaviour_;
    std::vector<ElbowRoom::Other> near_;
    ElbowRoom elbow_room_;
    Gait gait_;
    FriendMaker friends_;
    SmallTalk talk_;
    HandActor hands_;
    Echo echo_;
    Dresser dresser_;
    ThingArrival things_;
    wire::WorldPosition middle_{};
    TimePoint started_at_;
    TimePoint last_step_at_;
    TimePoint joined_at_{};
    std::optional<std::uint32_t> first_tick_;
    std::size_t most_others_seen_ = 0;
    double total_age_ticks_ = 0.0;
    std::uint32_t steps_in_world_ = 0;
    std::uint32_t steps_without_ground_ = 0;
};

}  // namespace vw::bot
