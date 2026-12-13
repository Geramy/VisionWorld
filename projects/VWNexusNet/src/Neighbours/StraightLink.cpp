#include <VWNexusNet/Neighbours/StraightLink.hpp>

#include <map>
#include <utility>

namespace vw::nexus {

StraightLink::StraightLink(NexusClient client)
    : client_(std::move(client)), datagrams_(client_, kPort, kMaxWaitingFromOne) {}

StraightLink::~StraightLink() { client_->introduce_peers({}, kPort); }

void StraightLink::introduce(const std::vector<IntroductionLetter::Device>& devices) {
    std::vector<lnsdk::IntroducedPeer> peers;
    std::map<TunnelAddress, PlayerId> players;
    for (const auto& [player, peer] : devices) {
        const auto address = TunnelAddress::parse(peer.tunnel_ip);
        if (address && players.emplace(*address, player).second) {
            peers.push_back(peer);
        }
    }
    ways_.replace(players);
    client_->introduce_peers(std::move(peers), kPort);
}

bool StraightLink::send(PlayerId to, ByteView frame) {
    const auto address = ways_.way_to(to, std::chrono::steady_clock::now());
    if (!address) {
        return false;
    }
    datagrams_.send(net::SocketAddress::from_ipv4(address->number(), kPort), frame);
    return true;
}

}  // namespace vw::nexus
