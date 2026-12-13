#include <VWShared/Net/FrameReader.hpp>
#include <VWShared/Net/LinkTransport.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>
#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

#include <gtest/gtest.h>
#include <poll.h>

#include <array>
#include <cerrno>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vw::net {
namespace {

using namespace std::chrono_literals;

SocketAddress machine(const std::string& host, std::uint16_t port = 4000) {
    return SocketAddress::resolve(host, port).front();
}

/// Datagrams whose sender is whatever the test says, as on the internet.
template <bool KnowsDevices>
class ForgedDatagrams {
public:
    struct Traffic {
        std::vector<std::pair<SocketAddress, ByteBuffer>> to_server;
        std::vector<std::string> sent_to;
    };

    static constexpr bool kKnowsDevices = KnowsDevices;

    explicit ForgedDatagrams(std::shared_ptr<Traffic> traffic) : traffic_(std::move(traffic)) {}

    void send(const SocketAddress& to, ByteView) { traffic_->sent_to.push_back(to.host()); }

    template <typename Handler>
    void receive(Handler&& handler) {
        for (const auto& [from, bytes] : std::exchange(traffic_->to_server, {})) {
            handler(from, ByteView{bytes});
        }
    }

    void wait(std::chrono::milliseconds) const {}
    static std::string host_of(const SocketAddress&) { return {}; }
    static std::optional<DeviceKey> device_of(const SocketAddress&, TimePoint) {
        return DeviceKey{};
    }

private:
    std::shared_ptr<Traffic> traffic_;
};

template <typename Datagrams>
class Server : public LinkTransport<Server<Datagrams>, Datagrams> {
public:
    Server(Datagrams datagrams, TcpListener listener)
        : LinkTransport<Server, Datagrams>(std::move(datagrams), std::move(listener), 4, {}) {}
};

/// Someone connects over TCP from 127.0.0.1. Anyone who does can forge the sender of a
/// datagram, so the server must not send anything to where a datagram claims to be from.
template <bool KnowsDevices>
class SomeoneConnected : public testing::Test {
protected:
    using Datagrams = ForgedDatagrams<KnowsDevices>;

    void SetUp() override {
        const auto server = machine("127.0.0.1", port_);
        ASSERT_TRUE(::connect(tcp_.descriptor(), server.data(), server.size()) == 0 ||
                    errno == EINPROGRESS);
        std::array<std::byte, 256> buffer;
        FrameReader reader;
        for (int i = 0; i < 1'000 && !ticket_; ++i) {
            poll();
            tcp_.wait_for(POLLIN, 5ms);
            const auto size = ::recv(tcp_.descriptor(), buffer.data(), buffer.size(), 0);
            if (size > 0) {
                reader.push(ByteView{buffer}.first(static_cast<std::size_t>(size)));
            }
            if (const auto frame = reader.next()) {
                ticket_ = packets::VWUdpTicketPacket::parse(ByteView{*frame}.subspan(1))->ticket();
            }
        }
        ASSERT_TRUE(ticket_);
    }

    void poll() {
        server_.poll([](PeerId, packets::Channel, ByteView) {});
    }

    void datagram_from(const SocketAddress& from) {
        const auto keep_alive = packets::VWKeepAlivePacket{}.to_frame();
        traffic_->to_server.emplace_back(from, Datagram{*ticket_, keep_alive}.to_bytes());
        poll();
    }

    /// What the world does with each step for everyone who is in.
    void stream() {
        for (int i = 0; i < 10; ++i) {
            server_.send(PeerId{1}, packets::VWAvatarsPacket{1, {}});
            poll();
        }
    }

    std::shared_ptr<typename Datagrams::Traffic> traffic_ =
        std::make_shared<typename Datagrams::Traffic>();
    TcpListener listener_{machine("127.0.0.1", 0)};
    std::uint16_t port_ = listener_.port();
    Server<Datagrams> server_{Datagrams{traffic_}, std::move(listener_)};
    Socket tcp_ = Socket::open(AF_INET, SOCK_STREAM);
    std::optional<UdpTicket> ticket_;
};

using DatagramSourceTest = SomeoneConnected<false>;
using KnownDeviceSourceTest = SomeoneConnected<true>;

TEST_F(DatagramSourceTest, NothingGoesToAMachineThatDidNotConnect) {
    for (const auto* stranger : {"198.51.100.7", "127.0.0.2", "2001:db8::7"}) {
        datagram_from(machine(stranger));
        stream();
        EXPECT_EQ(server_.peer_count(), 0U) << stranger;
        EXPECT_EQ(server_.origin_of(PeerId{1}), "") << stranger;
        EXPECT_TRUE(traffic_->sent_to.empty()) << stranger;
    }
}

TEST_F(DatagramSourceTest, WhoConnectedStillComesInAfterAForgery) {
    datagram_from(machine("198.51.100.7"));
    datagram_from(machine("127.0.0.1", 5000));
    EXPECT_EQ(server_.peer_count(), 1U);
    EXPECT_EQ(server_.origin_of(PeerId{1}), "127.0.0.1");
    datagram_from(machine("198.51.100.7"));
    stream();
    datagram_from(machine("127.0.0.1", 5001));
    EXPECT_FALSE(traffic_->sent_to.empty());
    for (const auto& host : traffic_->sent_to) {
        EXPECT_EQ(host, "127.0.0.1");
    }
}

TEST_F(KnownDeviceSourceTest, ANetworkThatKnowsTheDeviceDecidesItself) {
    datagram_from(machine("10.64.0.7"));
    EXPECT_EQ(server_.peer_count(), 1U);
    EXPECT_EQ(server_.origin_of(PeerId{1}), "10.64.0.7");
}

}  // namespace
}  // namespace vw::net
