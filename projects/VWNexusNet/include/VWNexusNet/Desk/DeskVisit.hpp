#pragma once

#include <VWNexusNet/Desk/CodeDesk.hpp>

#include <VWShared/Net/Socket.hpp>

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>

struct ssl_ctx_st;
struct ssl_st;

namespace vw::nexus {

/// One connection to the desk, from TLS to the answer. Nothing here waits.
class DeskVisit {
public:
    enum class State : std::uint8_t {
        Handshake,
        Request,
        /// Has asked for a code, and gets one with answer().
        Waiting,
        Answer,
        Over
    };
    using TimePoint = std::chrono::steady_clock::time_point;

    /// `tls` must outlive this.
    DeskVisit(net::Socket socket, ssl_ctx_st* tls, std::string from, TimePoint ends_at);

    /// Goes as far as what has arrived allows.
    void proceed();
    void answer(const CodeDesk::Answer& answer);
    /// The other side is gone.
    void end() { state_ = State::Over; }

    [[nodiscard]] State state() const { return state_; }
    /// Whose limits it counts towards.
    [[nodiscard]] const std::string& from() const { return from_; }
    /// However busy the other side keeps the connection, it ends then.
    [[nodiscard]] TimePoint ends_at() const { return ends_at_; }
    [[nodiscard]] int descriptor() const { return socket_.descriptor(); }
    /// What to wait for with poll(2).
    [[nodiscard]] short events() const { return state_ == State::Waiting ? short{0} : events_; }

private:
    struct Free {
        void operator()(ssl_st* tls) const;
    };

    /// What `call(tls)` of OpenSSL gives when it did its work, else 0. Then it has
    /// to be repeated later, or the visit is over.
    template <typename Call>
    [[nodiscard]] int attempt(Call&& call);
    void read_request();

    net::Socket socket_;
    std::unique_ptr<ssl_st, Free> tls_;
    std::string from_;
    TimePoint ends_at_;
    State state_ = State::Handshake;
    short events_;
    std::string request_;
    std::string answer_;
};

}  // namespace vw::nexus
