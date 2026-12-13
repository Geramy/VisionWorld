#pragma once

#include <VWBot/Link/BadLink.hpp>
#include <VWBot/Link/LateQueue.hpp>
#include <VWShared/Net/Message.hpp>
#include <VWShared/Net/WrappedTransport.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>

namespace vw::bot {

/// A client's transport over a bad connection. Wrap the client's and leave the server's as
/// it is. Only frames are late or lost: that a peer came or went is known at once.
template <typename Inner>
class BadTransport : public net::WrappedTransport<BadTransport<Inner>, Inner> {
public:
    using Clock = std::function<TimePoint()>;

    BadTransport(Inner inner, const LinkQuality& quality, std::uint32_t seed, Clock clock)
        : Base(std::move(inner)),
          clock_(std::move(clock)),
          out_(quality, seed, clock_()),
          in_(quality, seed + 1, clock_()) {}

    /// Passes on what is due. Call it often, as a real link does not wait for a frame
    /// to be drawn.
    void carry() {
        const auto now = clock_();
        const auto hold_back = [&](PeerId from, packets::Channel channel, ByteView frame) {
            hold(in_, arriving_, {from, channel, {frame.begin(), frame.end()}}, now);
        };
        Base::do_poll(hold_back);
        while (auto message = leaving_.take(now)) {
            Base::do_send(message->from, message->channel, std::move(message->frame));
        }
    }

private:
    using Base = net::WrappedTransport<BadTransport, Inner>;
    friend Base;
    friend class net::ITransport<BadTransport>;

    using Queue = LateQueue<net::Message>;

    static void hold(BadLink& link, Queue& queue, net::Message message, TimePoint now) {
        const auto arrives_at = message.channel == packets::Channel::Reliable
                                    ? std::optional{link.stream_arrives(now)}
                                    : link.datagram_arrives(now);
        queue.hold(arrives_at, std::move(message));
    }

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
        hold(out_, leaving_, {to, channel, std::move(frame)}, clock_());
        return true;
    }

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        carry();
        const auto now = clock_();
        std::size_t count = 0;
        while (const auto message = arriving_.take(now)) {
            handler(message->from, message->channel, ByteView{message->frame});
            ++count;
        }
        return count;
    }

    Clock clock_;
    BadLink out_;
    BadLink in_;
    /// In `leaving_` a message's `from` is whom it goes to.
    Queue leaving_;
    Queue arriving_;
};

}  // namespace vw::bot
