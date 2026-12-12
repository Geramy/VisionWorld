#pragma once

#include <VWLand/Core/Outcome.hpp>
#include <VWLand/Storage/LandChanges.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <utility>

namespace vw::server {

/// Who asked for what is being stored.
template <typename Made>
class WaitingRequests {
public:
    struct Answer {
        PeerId to{};
        packets::VWLandAnswerPacket packet;
    };

    /// `made` finds what the answer has to name.
    void add(land::Ticket ticket, PeerId peer, std::uint32_t request, Made made) {
        waiting_.emplace(ticket, Waiting{.peer = peer, .request = request, .made = made});
    }

    /// Empty when no player asked for it.
    [[nodiscard]] std::optional<Answer> take(land::Ticket ticket,
                                             const land::Outcome<land::LandChanges>& outcome) {
        const auto found = waiting_.find(ticket);
        if (found == waiting_.end()) {
            return std::nullopt;
        }
        const auto [peer, request, made] = found->second;
        waiting_.erase(found);
        using Packet = packets::VWLandAnswerPacket;
        if (!outcome) {
            return Answer{peer, Packet::refused(request, outcome.refusal())};
        }
        return Answer{peer, Packet::done(request, made(*outcome))};
    }

private:
    struct Waiting {
        PeerId peer{};
        std::uint32_t request = 0;
        Made made = nullptr;
    };

    std::map<land::Ticket, Waiting> waiting_;
};

}  // namespace vw::server
