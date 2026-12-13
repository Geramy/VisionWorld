#include <VWNexusNet/Desk/DeskServer.hpp>

#include <VWNexusNet/Desk/Neighbourhood.hpp>
#include <VWNexusNet/Desk/TlsIdentity.hpp>

#include <openssl/ssl.h>
#include <poll.h>

#include <csignal>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vw::nexus {
namespace {

/// How late an answer of the clerk, or the end of a visit, is noticed.
constexpr int kMomentMilliseconds = 20;
constexpr std::size_t kMaxArrivalsAtOnce = 64;

}  // namespace

void DeskServer::Free::operator()(ssl_ctx_st* tls) const {
    SSL_CTX_free(tls);
}

DeskServer::Tls DeskServer::tls_of(const lnsdk::Identity& identity,
                                   const std::string& certificate) {
    Tls tls{SSL_CTX_new(TLS_server_method())};
    if (!tls || !TlsIdentity::require_tls13(tls.get()) ||
        !TlsIdentity::show(tls.get(), identity, certificate) ||
        SSL_CTX_set_num_tickets(tls.get(), 0) != 1) {
        throw std::runtime_error("cannot set up TLS");
    }
    return tls;
}

DeskServer::DeskServer(CodeDesk& desk, const lnsdk::Identity& identity,
                       const std::string& certificate, const Door& door, const Limits& limits)
    : limits_(limits),
      identity_(identity),
      tls_(tls_of(identity, certificate)),
      listener_(net::SocketAddress::resolve(door.address, door.port).front()),
      arrivals_({limits.visits_of_each_per_minute, limits.visits_of_each_per_minute}),
      clerk_(desk),
      thread_([this](const std::stop_token& stop) { work(stop); }) {}

void DeskServer::show(const std::string& certificate) {
    auto tls = tls_of(identity_, certificate);
    const std::scoped_lock lock{tls_mutex_};
    tls_ = std::move(tls);
}

void DeskServer::work(const std::stop_token& stop) {
    // OpenSSL writes to connections that may be closed already.
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &signals, nullptr);

    while (!stop.stop_requested()) {
        wait_and_proceed();
        for (const auto& [number, answer] : clerk_.take_answers()) {
            if (const auto visit = visits_.find(number); visit != visits_.end()) {
                visit->second.answer(answer);
                note(!answer.body.empty());
            }
        }
        const auto now = std::chrono::steady_clock::now();
        std::erase_if(visits_, [now](const auto& entry) {
            return entry.second.state() == DeskVisit::State::Over || now >= entry.second.ends_at();
        });
        for (std::size_t count = 0; count < kMaxArrivalsAtOnce; ++count) {
            auto arrived = listener_.accept_socket();
            if (!arrived) {
                break;
            }
            let_in(std::move(arrived->first), arrived->second);
        }
    }
}

void DeskServer::wait_and_proceed() {
    std::vector<pollfd> waiting{{listener_.socket().descriptor(), POLLIN, 0}};
    for (const auto& [number, visit] : visits_) {
        waiting.push_back({visit.descriptor(), visit.events(), 0});
    }
    ::poll(waiting.data(), static_cast<nfds_t>(waiting.size()), kMomentMilliseconds);

    auto entry = waiting.begin();
    for (auto& [number, visit] : visits_) {
        ++entry;
        if (entry->revents == 0) {
            continue;
        }
        if (visit.state() == DeskVisit::State::Waiting) {
            // It waits for us, so this can only mean that it is gone.
            visit.end();
            continue;
        }
        visit.proceed();
        if (visit.state() == DeskVisit::State::Waiting) {
            clerk_.ask({number, visit.from(), visit.ends_at()});
        }
    }
}

void DeskServer::let_in(net::Socket socket, const net::SocketAddress& address) {
    auto from = Neighbourhood::of(address);
    if (arrivals_.allow(from) && has_room(from, limits_.visits_of_each) &&
        has_room({}, limits_.visits)) {
        // A visit keeps what it needs of tls_ when that changes.
        const std::scoped_lock lock{tls_mutex_};
        visits_.try_emplace(next_visit_++, std::move(socket), tls_.get(), std::move(from),
                            std::chrono::steady_clock::now() + limits_.visit_time);
    } else {
        note(false);
    }
}

void DeskServer::note(bool has_code) {
    const std::scoped_lock lock{tally_mutex_};
    ++(has_code ? tally_.codes : tally_.turned_away);
}

DeskServer::Tally DeskServer::take_tally() {
    const std::scoped_lock lock{tally_mutex_};
    return std::exchange(tally_, {});
}

bool DeskServer::has_room(const std::string& from, std::size_t most) {
    std::size_t count = 0;
    auto slowest = visits_.end();
    for (auto visit = visits_.begin(); visit != visits_.end(); ++visit) {
        if (!from.empty() && visit->second.from() != from) {
            continue;
        }
        ++count;
        if (slowest == visits_.end() && visit->second.state() <= DeskVisit::State::Request) {
            slowest = visit;
        }
    }
    if (count < most) {
        return true;
    }
    if (slowest == visits_.end()) {
        return false;
    }
    visits_.erase(slowest);
    return true;
}

}  // namespace vw::nexus
