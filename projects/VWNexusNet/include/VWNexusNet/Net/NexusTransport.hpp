#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Identity/WorldBadge.hpp>
#include <VWNexusNet/Neighbours/StraightLink.hpp>
#include <VWNexusNet/Net/Asking.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/NexusDatagrams.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Net/LinkTransport.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace vw::nexus {

/// A LinkTransport inside a WireGuard tunnel. Everything is encrypted, and
/// address_of() names the device that a peer really is. Anybody in the network can say
/// that they run the world, so a client asks for a proof before anything else.
class NexusTransport : public net::LinkTransport<NexusTransport, NexusDatagrams> {
public:
    /// Who a client is, and who has to have let the server run the world.
    struct Trust {
        PublicKey owner;
        DeviceKey own_device;
    };

    /// Waits for players, over TCP and UDP at `port` inside the tunnel. Throws
    /// std::runtime_error when it cannot. `badge` is shown to those who ask.
    [[nodiscard]] static NexusTransport listen(const NexusClient& client, std::uint16_t port,
                                               std::size_t max_clients,
                                               std::shared_ptr<const WorldBadge> badge,
                                               const net::LinkTimes& times = {});

    /// Connects to the server at `address`, which is then the peer kServer. A
    /// client may have several of these, to different servers. Throws
    /// std::runtime_error when it does not answer in time, or cannot prove that it
    /// runs the world. Nothing about the player is sent before that.
    [[nodiscard]] static NexusTransport connect(const NexusClient& client, TunnelAddress address,
                                                std::uint16_t port, const Trust& trust,
                                                std::chrono::milliseconds timeout,
                                                const net::LinkTimes& times = {},
                                                const Asking& asking = {});

    /// For a client: what the server speaks, see kProtocolVersion.
    [[nodiscard]] std::uint32_t protocol() const { return protocol_; }

    /// For a client: how long the server took to prove itself, there and back.
    [[nodiscard]] std::chrono::microseconds answer_time() const { return answer_time_; }

    /// For a client, which calls it all the time while it plays.
    void flush() {
        if (visit_) {
            *visit_->last_flush = std::chrono::steady_clock::now();
        }
        Link::flush();
    }
    using Moment = std::atomic<std::chrono::steady_clock::time_point>;
    /// Stays when the transport is gone, and says since when the client is away.
    [[nodiscard]] std::shared_ptr<const Moment> last_flush() const {
        return visit_ ? visit_->last_flush : nullptr;
    }

    /// For a client: own_proof() then shows the server that `person` wears this device.
    void speak_for(const lnsdk::Identity& person, const DeviceKey& device) {
        wearer_.emplace(person, device);
    }

private:
    friend class net::ITransport<NexusTransport>;
    using Link = net::LinkTransport<NexusTransport, NexusDatagrams>;
    using Link::Link;

    /// On the server's side questions are answered here, and each client has only one. On
    /// the client's side introductions are taken.
    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        auto others = [&](PeerId from, packets::Channel channel, ByteView frame) {
            if (badge_ ? !take_question(from, channel, frame)
                       : !take_introductions(channel, frame)) {
                handler(from, channel, frame);
            }
        };
        return Link::do_poll(others);
    }
    [[nodiscard]] std::vector<PeerId> do_take_departed();

    /// True when the frame was one. Whoever asks again is dropped.
    [[nodiscard]] bool take_question(PeerId from, packets::Channel channel, ByteView frame);
    /// The client's side. Whatever else comes before the proof is thrown away unread.
    [[nodiscard]] std::optional<PublicKey> await_proof(const Trust& trust, TimePoint deadline);

    /// Players who share a device, as bots do, are left to the server: an address in the
    /// tunnel would not say which of them is meant.
    [[nodiscard]] bool do_introduce(PeerId to, std::span<const net::Acquaintance> others);
    [[nodiscard]] static IntroductionLetter::Device device_behind(const net::Acquaintance& other,
                                                                  const lnsdk::MeshPeer& member,
                                                                  const lnsdk::MeshPeer& asking);
    [[nodiscard]] std::optional<lnsdk::MeshPeer> member_of(PeerId peer);
    /// True when the frame was one.
    [[nodiscard]] bool take_introductions(packets::Channel channel, ByteView frame);

    [[nodiscard]] bool do_send_straight(PlayerId to, ByteView frame) {
        return straight_ && straight_->send(to, frame);
    }
    template <typename Handler>
    void do_poll_straight(Handler& handler) {
        if (straight_) {
            straight_->poll(handler);
        }
    }

    [[nodiscard]] std::optional<PersonProof> do_own_proof();
    [[nodiscard]] bool do_vouches_for(PeerId peer, const PersonProof& proof);

    std::optional<std::pair<lnsdk::Identity, DeviceKey>> wearer_;
    std::shared_ptr<const WorldBadge> badge_;
    std::set<PeerId> answered_;
    std::uint32_t protocol_ = 0;
    std::chrono::microseconds answer_time_{};

    /// What a client needs to believe an introduction: which server it is with, and itself.
    struct Visit {
        NexusClient client;
        DeviceKey own_device{};
        PublicKey server;
        std::shared_ptr<Moment> last_flush;
    };
    std::optional<Visit> visit_;
    /// From the first introduction on.
    std::unique_ptr<StraightLink> straight_;
};

}  // namespace vw::nexus
