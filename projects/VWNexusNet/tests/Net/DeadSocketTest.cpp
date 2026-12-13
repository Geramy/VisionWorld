#include <httplib.h>

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <csignal>
#include <future>
#include <memory>
#include <thread>

namespace vw::nexus {
namespace {

// A connection that iOS took away answers "not connected" for ever, and looks ready on
// Linux. See the patch of the HTTP library in third_party/lemonade-nexus/patches.
TEST(DeadSocketTest, AHandshakeEndsWhenItsConnectionIsGone) {
    constexpr int kTimeoutSeconds = 2;
    std::signal(SIGPIPE, SIG_IGN);
    const int listener = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t size = sizeof(address);
    ASSERT_EQ(::bind(listener, reinterpret_cast<const sockaddr*>(&address), size), 0);
    ASSERT_EQ(::listen(listener, 1), 0);
    ASSERT_EQ(::getsockname(listener, reinterpret_cast<sockaddr*>(&address), &size), 0);

    // Left behind when the test fails, as nothing could end it.
    auto client = std::make_shared<httplib::SSLClient>("127.0.0.1", ntohs(address.sin_port));
    client->set_connection_timeout(kTimeoutSeconds);
    client->set_read_timeout(kTimeoutSeconds);
    const auto socket = std::make_shared<std::atomic<int>>(-1);
    client->set_socket_options([socket](socket_t opened) { *socket = opened; });
    std::promise<bool> promise;
    auto answered = promise.get_future();
    std::thread{[client, promise = std::move(promise)]() mutable {
        promise.set_value(static_cast<bool>(client->Get("/")));
    }}.detach();
    ASSERT_EQ(answered.wait_for(std::chrono::milliseconds{300}), std::future_status::timeout);

    const int never_connected = ::socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_GE(::dup2(never_connected, *socket), 0);
    ASSERT_EQ(answered.wait_for(std::chrono::seconds{kTimeoutSeconds + 3}),
              std::future_status::ready);
    EXPECT_FALSE(answered.get());
    ::close(never_connected);
    ::close(listener);
}

}  // namespace
}  // namespace vw::nexus
