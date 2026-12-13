#pragma once

#include <VWNexusNet/Neighbours/IntroductionLetter.hpp>
#include <VWNexusNet/Neighbours/StraightWays.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/NexusDatagrams.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>

#include <chrono>
#include <cstdint>
#include <vector>

namespace vw::nexus {

/// Exchanges packets with the devices of other players, past the server: directly where the
/// networks of both allow it, and through a relay of Nexus, which cannot read them, where
/// not. One port is all that another player reaches on this device.
class StraightLink {
public:
    /// The same on every device. The game itself takes one from 49152 on.
    static constexpr std::uint16_t kPort = 7805;

    /// Throws std::runtime_error when the tunnel is closed.
    explicit StraightLink(NexusClient client);
    ~StraightLink();
    StraightLink(const StraightLink&) = delete;
    StraightLink& operator=(const StraightLink&) = delete;

    /// In place of all earlier ones.
    void introduce(const std::vector<IntroductionLetter::Device>& devices);

    /// See net::ITransport::send_straight.
    [[nodiscard]] bool send(PlayerId to, ByteView frame);

    template <typename Handler>
    void poll(Handler& handler) {
        const auto now = std::chrono::steady_clock::now();
        datagrams_.receive([&](const net::SocketAddress& from, ByteView bytes) {
            const auto address = from.ipv4();
            if (!address || from.port() != kPort) {
                return;
            }
            if (const auto heard = ways_.take(TunnelAddress{*address}, bytes, now)) {
                handler(heard->first, heard->second);
            }
        });
        ways_.greet(now, [this](TunnelAddress to, const StraightWays::Greeting& greeting) {
            datagrams_.send(net::SocketAddress::from_ipv4(to.number(), kPort), greeting);
        });
    }

private:
    /// What somebody says and shows in half a second.
    static constexpr std::size_t kMaxWaitingFromOne = 64;

    NexusClient client_;
    NexusDatagrams datagrams_;
    StraightWays ways_;
};

}  // namespace vw::nexus
