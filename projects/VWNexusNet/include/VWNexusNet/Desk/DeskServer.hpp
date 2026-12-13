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
#include <mutex>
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

    struct Door {
        std::string address;
        /// 0 picks a free one.
        std::uint16_t port;
    };

    /// For whoever watches the desk. It knows nobody.
    struct Tally {
        std::size_t codes = 0;
        /// Were told to come back, or got no answer at all.
        std::size_t turned_away = 0;

        bool operator==(const Tally&) const = default;
    };

    /// `certificate` is for `identity`, see TlsIdentity. `desk` must outlive this.
    /// Throws std::runtime_error when it cannot listen.
    DeskServer(CodeDesk& desk, const lnsdk::Identity& identity, const std::string& certificate,
               const Door& door, const Limits& limits);

    /// Shows another certificate to everyone who comes from now on. Throws
    /// std::runtime_error when that is none, and keeps the old one.
    void show(const std::string& certificate);

    [[nodiscard]] std::uint16_t port() const { return listener_.port(); }

    /// What happened since the last call.
    [[nodiscard]] Tally take_tally();

private:
    struct Free {
        void operator()(ssl_ctx_st* tls) const;
    };
    using Tls = std::unique_ptr<ssl_ctx_st, Free>;

    [[nodiscard]] static Tls tls_of(const lnsdk::Identity& identity,
                                    const std::string& certificate);

    void work(const std::stop_token& stop);
    /// Until a connection has something to say, or for a moment.
    void wait_and_proceed();
    void let_in(net::Socket socket, const net::SocketAddress& address);
    /// Whether one more has a place among the visits from `from`, or among all when
    /// that is empty. If `most` are there, the one that has taken longest to say what
    /// it wants has to go.
    [[nodiscard]] bool has_room(const std::string& from, std::size_t most);
    void note(bool has_code);

    Limits limits_;
    lnsdk::Identity identity_;
    std::mutex tls_mutex_;
    Tls tls_;
    net::TcpListener listener_;
    ::nexus::network::RateLimiter arrivals_;
    /// In the order of their arrival.
    std::map<std::uint64_t, DeskVisit> visits_;
    std::uint64_t next_visit_ = 1;
    std::mutex tally_mutex_;
    Tally tally_;
    CodeClerk clerk_;
    std::jthread thread_;
};

}  // namespace vw::nexus
