#pragma once

#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Net/Message.hpp>

#include <cstddef>
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace vw::net {

/// One peer of a LoopbackNetwork, which creates it.
class LoopbackTransport : public ITransport<LoopbackTransport> {
public:
    /// When this many unreliable frames of one sender wait, its oldest is dropped.
    static constexpr std::size_t kMaxQueuedUnreliable = 64;

private:
    friend class ITransport<LoopbackTransport>;
    friend class LoopbackNetwork;

    using Queue = std::deque<Message>;
    struct Member {
        std::weak_ptr<Queue> inbox;
        std::string origin;
        /// Those who want to hear nothing more from this peer.
        std::set<PeerId> refused_by;
    };
    using Directory = std::map<PeerId, Member>;

    LoopbackTransport(PeerId self, std::shared_ptr<Queue> inbox,
                      std::shared_ptr<Directory> directory);

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        const Queue received = std::exchange(*inbox_, {});
        for (const auto& message : received) {
            if (!has_refused(message.from)) {
                handler(message.from, message.channel, ByteView{message.frame});
            }
        }
        return received.size();
    }

    void do_drop(PeerId peer);
    [[nodiscard]] bool has_refused(PeerId peer) const;
    [[nodiscard]] std::string do_origin_of(PeerId peer) const;
    [[nodiscard]] static bool do_keeps_private(PeerId) { return true; }
    [[nodiscard]] static std::optional<DeviceKey> do_device_of(PeerId) { return std::nullopt; }
    [[nodiscard]] static std::optional<PersonProof> do_own_proof() { return std::nullopt; }
    [[nodiscard]] static bool do_vouches_for(PeerId, const PersonProof&) { return false; }

    /// Nobody connects in one process, so whoever speaks has just arrived.
    [[nodiscard]] static std::vector<PeerId> do_take_arrived() { return {}; }

    /// Peers in one process do not vanish.
    [[nodiscard]] static std::vector<PeerId> do_take_departed() { return {}; }

    /// Everything arrives at once.
    [[nodiscard]] static std::size_t do_unsent_bytes(PeerId) { return 0; }

    PeerId self_;
    std::shared_ptr<Queue> inbox_;
    std::shared_ptr<Directory> directory_;
};

}  // namespace vw::net
