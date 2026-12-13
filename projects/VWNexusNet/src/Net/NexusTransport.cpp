#include <VWNexusNet/Net/NexusTransport.hpp>

#include <VWNexusNet/Identity/PersonSignature.hpp>
#include <VWNexusNet/Identity/WorldSignature.hpp>
#include <VWShared/Net/LinkHandshake.hpp>
#include <VWShared/Net/TcpListener.hpp>
#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Neighbours/VWIntroductionsPacket.hpp>
#include <VWShared/Packets/Transport/VWWorldProofPacket.hpp>
#include <VWShared/Packets/Transport/VWWorldQuestionPacket.hpp>

#include <stdlib.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace vw::nexus {
namespace {

constexpr std::uint32_t kLoopback = 0x7F000001;

}  // namespace

// The SDK carries TCP between the tunnel and a socket that only this machine can
// reach. Someone else on this machine who connects to it gets no further: without
// datagrams through the tunnel nobody is let in.

NexusTransport NexusTransport::listen(const NexusClient& client, std::uint16_t port,
                                      std::size_t max_clients,
                                      std::shared_ptr<const WorldBadge> badge,
                                      const net::LinkTimes& times) {
    net::TcpListener listener{net::SocketAddress::from_ipv4(kLoopback, 0)};
    auto datagrams = NexusDatagrams::that_know_devices(client, port);
    const auto exposed =
        client->expose_service(port, "tcp:127.0.0.1:" + std::to_string(listener.port()));
    if (!exposed.ok) {
        throw std::runtime_error("cannot listen inside the tunnel: " + exposed.error);
    }
    NexusTransport transport{std::move(datagrams), std::move(listener), max_clients, times};
    transport.badge_ = std::move(badge);
    return transport;
}

NexusTransport NexusTransport::connect(const NexusClient& client, TunnelAddress address,
                                       std::uint16_t port, const Trust& trust,
                                       std::chrono::milliseconds timeout,
                                       const net::LinkTimes& times, const Asking& asking) {
    using Clock = std::chrono::steady_clock;
    constexpr std::chrono::milliseconds kLongestTry{2'000};
    // What leaves before both tunnels know each other is lost, so the first tries are short.
    auto patience = asking.patience;

    const auto deadline = Clock::now() + timeout;
    const auto name = address.text() + " in the tunnel";
    while (Clock::now() < deadline) {
        // Anew each time, as new sockets of the tunnel close it.
        const auto entrance = client->open_egress(address.text(), port);
        if (entrance == 0) {
            throw std::runtime_error("the tunnel is closed");
        }
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline -
                                                                                Clock::now());
        auto link = net::LinkHandshake::with(net::SocketAddress::from_ipv4(kLoopback, entrance),
                                             std::min(left, patience));
        patience = std::min(2 * patience, kLongestTry);
        if (link) {
            NexusTransport transport{NexusDatagrams::at_free_port(client), std::move(*link),
                                     net::SocketAddress::from_ipv4(address.number(), port), times};
            transport.await_server(name, deadline);
            const auto server = transport.await_proof(trust, deadline);
            if (!server) {
                throw std::runtime_error("the device at " + name +
                                         (transport.peer_count() == 0 ? " ended the connection"
                                                                      : " does not run the world"));
            }
            transport.visit_ = Visit{client, trust.own_device, *server,
                                     std::make_shared<Moment>(Clock::now())};
            return transport;
        }
        if (asking.before_again && Clock::now() < deadline) {
            asking.before_again();
        }
    }
    throw std::runtime_error("no server answers at " + name);
}

std::optional<PublicKey> NexusTransport::await_proof(const Trust& trust, TimePoint deadline) {
    using Dispatcher = packets::PacketDispatcher<packets::VWWorldProofPacket>;
    constexpr std::chrono::milliseconds kBetweenLooks{5};

    WorldQuestion question;
    ::arc4random_buf(question.data(), question.size());
    const auto asked = std::chrono::steady_clock::now();
    send(kServer, packets::VWWorldQuestionPacket{question});
    std::optional<PublicKey> server;
    bool has_answered = false;
    bool is_good = true;
    auto hear = [&](PeerId, packets::Channel channel, ByteView frame) {
        Dispatcher::dispatch(channel, frame, [&](const packets::VWWorldProofPacket& packet) {
            server = WorldSignature::server_of(packet.proof(), trust.owner, question,
                                               trust.own_device, std::chrono::system_clock::now());
            has_answered = true;
            is_good = is_good && server;
            protocol_ = packet.proof().protocol;
            answer_time_ = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - asked);
        });
    };
    while (!has_answered && peer_count() > 0 && std::chrono::steady_clock::now() < deadline) {
        Link::do_poll(hear);
        datagrams().wait(kBetweenLooks);
    }
    return is_good ? server : std::nullopt;
}

bool NexusTransport::take_question(PeerId from, packets::Channel channel, ByteView frame) {
    using Dispatcher = packets::PacketDispatcher<packets::VWWorldQuestionPacket>;
    const auto result = Dispatcher::dispatch(channel, frame, [&](const auto& packet) {
        const auto device = device_of(from);
        if (!device || !answered_.insert(from).second) {
            drop(from);
            return;
        }
        send(from, packets::VWWorldProofPacket{badge_->show(packet.question(), *device)});
    });
    if (result == packets::DispatchResult::Unknown || result == packets::DispatchResult::Empty) {
        return false;
    }
    if (result != packets::DispatchResult::Handled) {
        drop(from);
    }
    return true;
}

std::optional<lnsdk::MeshPeer> NexusTransport::member_of(PeerId peer) {
    const auto address = address_of(peer);
    const auto number = address ? address->ipv4() : std::nullopt;
    auto member = number ? datagrams().member_at(TunnelAddress{*number}) : std::nullopt;
    const auto key = member ? PublicKey::parse(member->mgmt_pubkey) : std::nullopt;
    // Somebody else may have the address by now.
    return key && key->bytes() == device_of(peer) ? member : std::nullopt;
}

IntroductionLetter::Device NexusTransport::device_behind(const net::Acquaintance& other,
                                                          const lnsdk::MeshPeer& member,
                                                          const lnsdk::MeshPeer& asking) {
    IntroductionLetter::Device device{.player = other.player, .peer = {}};
    device.peer.mesh_pubkey = member.mesh_pubkey;
    device.peer.tunnel_ip = member.tunnel_ip;
    device.peer.endpoint = member.endpoint;
    const auto host = [](const std::string& endpoint) {
        return endpoint.substr(0, endpoint.rfind(':'));
    };
    // Behind one router they may be in one home, and no one else could use these.
    if (!member.endpoint.empty() && host(member.endpoint) == host(asking.endpoint)) {
        device.peer.local_endpoints = member.local_endpoints;
    }
    return device;
}

bool NexusTransport::do_introduce(PeerId to, std::span<const net::Acquaintance> others) {
    const auto key = device_of(to);
    if (!badge_ || !key) {
        return true;
    }
    // Whoever is missing in the letter is cut off, so it goes out even when it is empty.
    std::vector<IntroductionLetter::Device> devices;
    const auto asking = member_of(to);
    bool knows_all = asking.has_value();
    for (const auto& other : others) {
        if (!links().is_alone_on_machine(to) || !links().is_alone_on_machine(other.peer)) {
            continue;
        }
        const auto member = member_of(other.peer);
        knows_all = knows_all && member;
        if (asking && member) {
            devices.push_back(device_behind(other, *member, *asking));
            // Nexus hears where somebody is only a while after they came.
            knows_all = knows_all && !member->endpoint.empty();
        }
    }
    send(to, badge_->introduce(*key, devices));
    return knows_all;
}

bool NexusTransport::take_introductions(packets::Channel channel, ByteView frame) {
    using Dispatcher = packets::PacketDispatcher<packets::VWIntroductionsPacket>;
    const auto result = Dispatcher::dispatch(channel, frame, [&](const auto& packet) {
        const auto devices =
            visit_ ? IntroductionLetter::read(packet, visit_->server, visit_->own_device,
                                              std::chrono::system_clock::now())
                   : std::nullopt;
        if (devices && !straight_ && !devices->empty()) {
            straight_ = std::make_unique<StraightLink>(visit_->client);
        }
        if (devices && straight_) {
            straight_->introduce(*devices);
        }
    });
    return result != packets::DispatchResult::Unknown && result != packets::DispatchResult::Empty;
}

std::vector<PeerId> NexusTransport::do_take_departed() {
    auto departed = Link::do_take_departed();
    for (const auto peer : departed) {
        answered_.erase(peer);
    }
    return departed;
}

std::optional<PersonProof> NexusTransport::do_own_proof() {
    const auto ticket = ticket_of(kServer);
    if (!wearer_ || !ticket) {
        return std::nullopt;
    }
    const auto& [person, device] = *wearer_;
    return PersonSignature::make(person, *ticket, device);
}

bool NexusTransport::do_vouches_for(PeerId peer, const PersonProof& proof) {
    const auto ticket = ticket_of(peer);
    const auto device = device_of(peer);
    return ticket && device && PersonSignature::is_good(proof, *ticket, *device);
}

}  // namespace vw::nexus
