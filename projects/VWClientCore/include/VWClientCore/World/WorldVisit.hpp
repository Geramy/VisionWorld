#pragma once

#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::client {

/// One stay on a server by someone in a headset. Places are metres from the spot
/// where the server let them in.
template <typename Transport>
class WorldVisit {
public:
    /// `number` must differ between visits.
    WorldVisit(Transport& transport, PeerId server, std::uint32_t number,
               const std::string& display_name)
        : client_(transport, server), number_(number) {
        client_.join(display_name);
    }

    /// Takes in what the server sent. Returns the others when there is news of them.
    [[nodiscard]] std::optional<AvatarSnapshot> receive() {
        const auto known = client_.update_count();
        client_.receive();
        if (client_.is_joined() && !start_) {
            start_ = client_.own()->position();
        }
        if (client_.update_count() == known) {
            return std::nullopt;
        }
        AvatarSnapshot snapshot{number_, client_.newest_tick(), client_.tick_rate_hz(), *start_, {}};
        for (const auto& [player, avatar] : client_.others().in_view()) {
            snapshot.avatars.push_back(avatar);
        }
        return snapshot;
    }

    /// Tells the server where the player is now. `seconds` is the time since the
    /// last call. Does nothing before the server has let the player in.
    void stand(const PlayerStance& stance, float seconds, std::uint32_t client_time_ms) {
        if (start_) {
            const auto place = moved_by(*start_, {stance.x, stance.metres_up, stance.z});
            client_.move_by(offset_between(client_.own()->position(), place), seconds,
                            client_time_ms, stance.yaw);
        }
    }

    /// Where the server put the player, when it did not believe their moves. Empty
    /// when it has not since the last call.
    [[nodiscard]] std::optional<wire::Vec3> take_correction() {
        if (client_.correction_count() == corrections_taken_) {
            return std::nullopt;
        }
        corrections_taken_ = client_.correction_count();
        return offset_between(*start_, client_.own()->position());
    }

    void leave() { client_.leave(); }

    [[nodiscard]] bool is_joined() const { return client_.is_joined(); }
    [[nodiscard]] std::size_t others_in_view() const { return client_.others().in_view().size(); }

private:
    WorldClient<Transport> client_;
    std::uint32_t number_;
    std::optional<wire::WorldPosition> start_;
    std::uint32_t corrections_taken_ = 0;
};

}  // namespace vw::client
