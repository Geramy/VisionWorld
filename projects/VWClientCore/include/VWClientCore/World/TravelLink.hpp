#pragma once

#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>

#include <atomic>
#include <optional>
#include <variant>

namespace vw::client {

/// Carries the player's wishes to travel to the network thread, and the answers back.
/// One thread wishes and takes the answers; one other does the rest.
class TravelLink {
public:
    /// A place, or the person to stand next to.
    using Destination = std::variant<wire::WorldPosition, PlayerId>;

    /// Forgotten when there is no connection at the moment.
    void travel_to(const Destination& destination) { wishes_.publish(destination); }
    /// The server's answer, once for each wish that reached it.
    [[nodiscard]] std::optional<packets::TravelResult> take_answer() {
        const auto* answer = answers_.take();
        return answer != nullptr ? std::optional{*answer} : std::nullopt;
    }

    [[nodiscard]] const Destination* take_wish() { return wishes_.take(); }
    void answer(packets::TravelResult result) { answers_.publish(result); }

    void set_asking(bool is_asking) { is_asking_ = is_asking; }
    /// While the server has not answered. Any thread may ask.
    [[nodiscard]] bool is_asking() const { return is_asking_; }

private:
    LatestValue<Destination> wishes_;
    LatestValue<packets::TravelResult> answers_;
    std::atomic<bool> is_asking_{false};
};

}  // namespace vw::client
