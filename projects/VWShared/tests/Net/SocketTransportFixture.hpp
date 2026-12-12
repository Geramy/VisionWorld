#pragma once

#include <VWShared/Net/SocketTransport.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace vw::net {

/// A server that the test runs by hand, and what it has received.
class SocketTransportFixture : public testing::Test {
protected:
    static constexpr std::chrono::milliseconds kPatience{5'000};

    static SocketTransport listen(const std::string& address, std::size_t max_clients = 4,
                                  const LinkTimes& times = {}) {
        return SocketTransport::listen(address, 0, max_clients, times);
    }

    /// False when `done` stays false for too long.
    static bool poll_until(SocketTransport& transport, std::vector<Message>& received,
                           const std::function<bool()>& done) {
        const auto give_up_at = std::chrono::steady_clock::now() + kPatience;
        while (std::chrono::steady_clock::now() < give_up_at) {
            transport.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
                received.push_back({from, channel, {frame.begin(), frame.end()}});
            });
            if (done()) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        return false;
    }

    static std::vector<Message> receive(SocketTransport& transport, std::size_t count) {
        std::vector<Message> received;
        EXPECT_TRUE(poll_until(transport, received, [&] { return received.size() >= count; }));
        return received;
    }

    bool serve_until(const std::function<bool()>& done) {
        return poll_until(server_, at_server_, done);
    }

    /// Lets the server run for a moment, to show that something does not happen.
    void serve_a_while() {
        const auto ends_at = std::chrono::steady_clock::now() + std::chrono::milliseconds{50};
        serve_until([&] { return std::chrono::steady_clock::now() >= ends_at; });
    }

    /// Connecting needs the server to answer, so it runs beside it.
    SocketTransport connect(const std::string& address = "127.0.0.1", const LinkTimes& times = {}) {
        std::optional<SocketTransport> client;
        std::string problem;
        std::atomic<bool> is_done = false;
        std::jthread connecting{[&] {
            try {
                client = SocketTransport::connect(address, server_.port(), kPatience, times);
            } catch (const std::runtime_error& error) {
                problem = error.what();
            }
            is_done = true;
        }};
        serve_until([&] { return is_done.load(); });
        connecting.join();
        if (!client) {
            throw std::runtime_error(problem);
        }
        return std::move(*client);
    }

    SocketTransport server_ = listen("127.0.0.1");
    std::vector<Message> at_server_;
};

}  // namespace vw::net
