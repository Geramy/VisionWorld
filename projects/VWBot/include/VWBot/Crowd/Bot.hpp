#pragma once

#include <VWBot/Behaviours/AnyBehaviour.hpp>
#include <VWBot/Crowd/BotReport.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <utility>

namespace vw::bot {

/// A player without a headset.
template <typename Transport>
class Bot {
public:
    Bot(Transport transport, PeerId server, std::string name, AnyBehaviour behaviour, TimePoint now)
        : transport_(std::move(transport)),
          client_(transport_, server),
          name_(std::move(name)),
          behaviour_(std::move(behaviour)),
          started_at_(now),
          last_step_at_(now) {
        client_.join(name_);
    }

    Bot(const Bot&) = delete;
    Bot& operator=(const Bot&) = delete;

    void step(TimePoint now) {
        const auto seconds = std::chrono::duration<float>(now - last_step_at_).count();
        last_step_at_ = now;

        const auto was_joined = client_.is_joined();
        client_.receive();
        if (!client_.is_joined()) {
            return;
        }
        if (!was_joined) {
            joined_at_ = now;
        }
        most_others_seen_ = std::max(most_others_seen_, client_.others().in_view().size());
        total_age_ticks_ += client_.others().average_age_ticks();
        ++steps_in_world_;
        const auto running = std::chrono::duration_cast<std::chrono::milliseconds>(now - started_at_);
        client_.move_by(behaviour_.step(seconds), seconds,
                        static_cast<std::uint32_t>(running.count()));
    }

    void leave() { client_.leave(); }

    [[nodiscard]] const client::WorldClient<Transport>& client() const { return client_; }
    [[nodiscard]] Transport& transport() { return transport_; }

    [[nodiscard]] BotReport report() const {
        const auto joined = client_.is_joined();
        const std::chrono::duration<double> in_world = joined ? last_step_at_ - joined_at_ : Duration{};
        return {name_,
                behaviour_.breaks_rules(),
                joined,
                in_world.count(),
                client_.tick_rate_hz(),
                client_.update_count(),
                client_.correction_count(),
                most_others_seen_,
                steps_in_world_ > 0 ? total_age_ticks_ / steps_in_world_ : 0.0,
                transport_.received_bytes()};
    }

private:
    Transport transport_;
    client::WorldClient<Transport> client_;
    std::string name_;
    AnyBehaviour behaviour_;
    TimePoint started_at_;
    TimePoint last_step_at_;
    TimePoint joined_at_{};
    std::size_t most_others_seen_ = 0;
    double total_age_ticks_ = 0.0;
    std::uint32_t steps_in_world_ = 0;
};

}  // namespace vw::bot
