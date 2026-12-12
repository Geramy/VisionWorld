#pragma once

#include <VWShared/Net/ITransport.hpp>

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// Only for tests: believes everyone who says who they are, which a real transport must
/// never do. A headset of the same number goes with each person.
template <typename Inner>
class TrustingTransport : public net::ITransport<TrustingTransport<Inner>> {
public:
    explicit TrustingTransport(Inner inner, std::uint8_t own_person = 0)
        : inner_(std::move(inner)), own_person_(own_person) {}

    void flush() { inner_.flush(); }

private:
    friend class net::ITransport<TrustingTransport<Inner>>;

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

    std::optional<DeviceKey> do_device_of(PeerId peer) {
        const auto found = devices_.find(peer);
        return found == devices_.end() ? std::nullopt : std::optional{found->second};
    }
    std::optional<PersonProof> do_own_proof() {
        return own_person_ == 0 ? std::nullopt
                                : std::optional{PersonProof{PersonKey{{own_person_}}, {}}};
    }
    bool do_vouches_for(PeerId peer, const PersonProof& proof) {
        devices_[peer] = proof.person.bytes;
        return true;
    }

    Inner inner_;
    std::uint8_t own_person_;
    std::map<PeerId, DeviceKey> devices_;
};

}  // namespace vw::bot
