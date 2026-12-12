#pragma once

#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Net/Message.hpp>

#include <cstddef>
#include <deque>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace vw::net {

/// One peer of a LoopbackNetwork, which creates it.
class LoopbackTransport : public ITransport<LoopbackTransport> {
public:
    /// When this many unreliable frames wait, the oldest is dropped.
    static constexpr std::size_t kMaxQueuedUnreliable = 64;

private:
    friend class ITransport<LoopbackTransport>;
    friend class LoopbackNetwork;

    using Queue = std::deque<Message>;
    using Directory = std::map<PeerId, std::weak_ptr<Queue>>;

    LoopbackTransport(PeerId self, std::shared_ptr<Queue> inbox,
                      std::shared_ptr<const Directory> directory);

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        const Queue received = std::exchange(*inbox_, {});
        for (const auto& message : received) {
            handler(message.from, message.channel, ByteView{message.frame});
        }
        return received.size();
    }

    /// Peers in one process do not vanish.
    [[nodiscard]] static std::vector<PeerId> do_take_departed() { return {}; }

    /// Everything arrives at once.
    [[nodiscard]] static std::size_t do_unsent_bytes(PeerId) { return 0; }

    PeerId self_;
    std::shared_ptr<Queue> inbox_;
    std::shared_ptr<const Directory> directory_;
};

}  // namespace vw::net
