#pragma once

#include <VWLand/People/People.hpp>
#include <VWServer/Chat/ChatRules.hpp>
#include <VWServer/Chat/Sealer.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>

#include <cstddef>
#include <deque>
#include <utility>
#include <vector>

namespace vw::server {

/// Hands messages to those who stand close by, a limited number in each step of the world.
/// Nothing is kept: who is not there or has too much waiting misses them.
class NearbyChat {
public:
    explicit NearbyChat(const ChatRules& rules) : rules_(rules) {}

    /// Returns false when there is too much to do. People who blocked each other do not
    /// read each other.
    [[nodiscard]] bool say(chat::Message message, const PlayerSession& speaker,
                           const SessionTable& sessions, const land::People& people);

    template <typename Transport>
    void step(net::ITransport<Transport>& transport, Sealer& sealer, TimePoint now) {
        for (auto left = rules_.copies_per_step; left > 0 && !waiting_.empty(); --left) {
            auto& first = waiting_.front();
            const auto [reader, person] = first.readers.back();
            first.readers.pop_back();
            --waiting_copies_;
            if (transport.unsent_bytes(reader) < kMaxWaitingBytes) {
                auto own = first.message;
                sealer.seal(own, person, now);
                transport.send(reader, packets::VWChatMessagePacket{std::move(own)});
            }
            if (first.readers.empty()) {
                waiting_.pop_front();
            }
        }
    }

private:
    /// Nothing is added while this much waits for a player, as in `PresenceNews`.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{64} * 1024;

    struct Delivery {
        chat::Message message;
        /// Never empty.
        std::vector<std::pair<PeerId, PersonId>> readers;
    };

    ChatRules rules_;
    std::deque<Delivery> waiting_;
    std::size_t waiting_copies_ = 0;
};

}  // namespace vw::server
