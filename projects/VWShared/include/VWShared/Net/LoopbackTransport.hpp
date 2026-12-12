#pragma once

#include <VWShared/Net/ITransport.hpp>

#include <cstddef>
#include <deque>
#include <memory>
#include <utility>

namespace vw::net {

/// Two ends joined in memory, for tests and for a client and server in one
/// process. Not thread-safe.
class LoopbackTransport : public ITransport<LoopbackTransport> {
public:
    /// When this many unreliable frames wait, the oldest is dropped.
    static constexpr std::size_t kMaxQueuedUnreliable = 64;

    /// `first` is the end that is known to the other as peer `first_id`.
    [[nodiscard]] static std::pair<LoopbackTransport, LoopbackTransport> make_pair(PeerId first_id,
                                                                                   PeerId second_id);

private:
    friend class ITransport<LoopbackTransport>;

    struct Message {
        packets::Channel channel;
        ByteBuffer frame;
    };
    using Queue = std::deque<Message>;

    LoopbackTransport(PeerId remote, std::shared_ptr<Queue> inbox, std::weak_ptr<Queue> outbox);

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        const Queue received = std::exchange(*inbox_, {});
        for (const auto& message : received) {
            handler(remote_, message.channel, ByteView{message.frame});
        }
        return received.size();
    }

    PeerId remote_;
    std::shared_ptr<Queue> inbox_;
    std::weak_ptr<Queue> outbox_;
};

}  // namespace vw::net
