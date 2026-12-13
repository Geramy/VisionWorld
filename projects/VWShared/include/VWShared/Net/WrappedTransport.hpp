#pragma once

#include <VWShared/Net/ITransport.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace vw::net {

/// CRTP base of a transport that does as another one does, apart from what Derived
/// declares itself. For that, Derived needs ITransport<Derived> as a friend.
template <typename Derived, typename Inner>
class WrappedTransport : public ITransport<Derived> {
public:
    void flush() { inner_.flush(); }

protected:
    explicit WrappedTransport(Inner inner) : inner_(std::move(inner)) {}

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
        return channel == packets::Channel::Reliable
                   ? inner_.send(to, Passed<packets::Channel::Reliable>{std::move(frame)})
                   : inner_.send(to, Passed<packets::Channel::Unreliable>{std::move(frame)});
    }
    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        return inner_.poll(handler);
    }
    std::vector<PeerId> do_take_arrived() { return inner_.take_arrived(); }
    std::vector<PeerId> do_take_departed() { return inner_.take_departed(); }
    std::size_t do_unsent_bytes(PeerId to) { return inner_.unsent_bytes(to); }
    void do_drop(PeerId peer) { inner_.drop(peer); }
    std::string do_origin_of(PeerId peer) { return inner_.origin_of(peer); }
    bool do_keeps_private(PeerId peer) { return inner_.keeps_private(peer); }
    std::optional<DeviceKey> do_device_of(PeerId peer) { return inner_.device_of(peer); }
    std::optional<PersonProof> do_own_proof() { return inner_.own_proof(); }
    bool do_vouches_for(PeerId peer, const PersonProof& proof) {
        return inner_.vouches_for(peer, proof);
    }
    [[nodiscard]] bool do_introduce(PeerId to, std::span<const Acquaintance> others) {
        return inner_.introduce(to, others);
    }
    bool do_send_straight(PlayerId to, ByteView frame) { return inner_.send_straight(to, frame); }
    template <typename Handler>
    void do_poll_straight(Handler& handler) {
        inner_.poll_straight(handler);
    }

private:
    friend class ITransport<Derived>;

    /// A packet that is already in its frame.
    template <packets::Channel kHow>
    class Passed : public packets::IVWPacket<Passed<kHow>> {
    public:
        static constexpr auto kId = packets::PacketId{};
        static constexpr auto kChannel = kHow;

        explicit Passed(ByteBuffer frame) : frame_(std::move(frame)) {}
        [[nodiscard]] const ByteBuffer& to_frame() const { return frame_; }

    private:
        ByteBuffer frame_;
    };

    Inner inner_;
};

}  // namespace vw::net
