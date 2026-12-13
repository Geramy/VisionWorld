#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Core/PersonKey.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>

namespace vw::server {

/// Where people were who have just left, so that someone whose headset slept, or who lost
/// their connection, goes on from there. Times are ticks of the world.
class KeptPlaces {
public:
    struct Place {
        wire::WorldPosition position;
        float yaw = 0.0F;
    };

    static constexpr std::uint32_t kMinutes = 10;

    explicit KeptPlaces(std::uint16_t tick_rate_hz) : ticks_kept_(kMinutes * 60 * tick_rate_hz) {}

    /// Nothing happens for a guest, whom nobody could recognise.
    void keep(const std::optional<PersonKey>& person, const PlayerSession* session,
              std::uint32_t now);

    /// The place of somebody who comes back. They get it once.
    [[nodiscard]] std::optional<Place> take(const std::optional<PersonKey>& person,
                                            std::uint32_t now);

    [[nodiscard]] std::size_t size() const { return places_.size(); }

private:
    void forget_old(std::uint32_t now);

    std::uint32_t ticks_kept_;
    std::map<PersonKey, std::pair<Place, std::uint32_t>> places_;
    std::uint32_t looked_at_ = 0;
};

}  // namespace vw::server
