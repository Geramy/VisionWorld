#pragma once

#include <VWNexusNet/Desk/CodeClerk.hpp>
#include <VWNexusNet/Desk/CodeDesk.hpp>
#include <VWNexusNet/Desk/DeskVisit.hpp>

#include <VWShared/Net/TcpListener.hpp>

#include <LemonadeNexus/Network/RateLimiter.hpp>
#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <thread>

struct ssl_ctx_st;

namespace vw::nexus {

/// Answers apps that want a code, over HTTPS. It is the only thing that people
/// outside the network can reach, so it can do nothing else. One thread looks after
/// all connections and never waits for one of them.
class DeskServer {
public:
    /// "Each" is a Neighbourhood.
    struct Limits {
        std::size_t visits = 256;
        std::size_t visits_of_each = 8;
        std::uint32_t visits_of_each_per_minute = 60;
        /// For a whole visit, from connecting to the last byte of the answer.
        std::chrono::milliseconds visit_time{8'000};
    };

    /// Port 0 picks a free one. `desk` must outlive this. Throws
    /// std::runtime_error when it cannot listen.
    DeskServer(CodeDesk& desk, const lnsdk::Identity& owner, const std::string& address,
               std::uint16_t port, const Limits& limits);

    [[nodiscard]] std::uint16_t port() const { return listener_.port(); }

private:
    struct Free {
        void operator()(ssl_ctx_st* tls) const;
    };
    using Tls = std::unique_ptr<ssl_ctx_st, Free>;

    [[nodiscard]] static Tls tls_of(const lnsdk::Identity& owner);

    void work(const std::stop_token& stop);
    /// Until a connection has something to say, or for a moment.
    void wait_and_proceed();
    void let_in(net::Socket socket, const net::SocketAddress& address);
    /// Whether one more has a place among the visits from `from`, or among all when
    /// that is empty. If `most` are there, the one that has taken longest to say what
    /// it wants has to go.
    [[nodiscard]] bool has_room(const std::string& from, std::size_t most);

    Limits limits_;
    Tls tls_;
    net::TcpListener listener_;
    ::nexus::network::RateLimiter arrivals_;
    /// In the order of their arrival.
    std::map<std::uint64_t, DeskVisit> visits_;
    std::uint64_t next_visit_ = 1;
    CodeClerk clerk_;
    std::jthread thread_;
};

}  // namespace vw::nexus
