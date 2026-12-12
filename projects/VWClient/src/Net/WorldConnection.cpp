#include <VWClient/Net/WorldConnection.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::chrono::seconds kConnectTimeout{2};
/// A server that connects but never lets the player in speaks another version.
constexpr std::chrono::seconds kWelcomeTimeout{5};
constexpr std::chrono::seconds kPauseBeforeRetry{2};

constexpr std::uint16_t kPollsPerSecond = 60;
constexpr std::uint32_t kPollsPerMove = 2;

std::uint32_t milliseconds_between(TimePoint from, TimePoint to) {
    return static_cast<std::uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(to - from).count());
}

}  // namespace

WorldConnection::WorldConnection(std::string_view addresses, SharedReport report)
    : report_(std::move(report)) {
    if (addresses.find_first_not_of(' ') == std::string_view::npos) {
        this->report(ConnectionState::NoServer);
    } else if (auto servers = ServerAddress::parse_list(addresses); !servers.empty()) {
        this->report(ConnectionState::Connecting);
        thread_ = std::jthread{[this, servers = std::move(servers)](const std::stop_token& stop) {
            run(stop, servers);
        }};
    } else {
        this->report(ConnectionState::BadAddress);
    }
}

void WorldConnection::run(const std::stop_token& stop,
                          const std::vector<ServerAddress>& addresses) {
    for (std::size_t next = 0; !stop.stop_requested();) {
        const auto& address = addresses[next];
        try {
            visit(stop, net::SocketTransport::connect(address.host, address.port, kConnectTimeout));
        } catch (const std::runtime_error&) {
            report(ConnectionState::NoAnswer);
            next = (next + 1) % addresses.size();
        }
        show_nobody();
        pause(stop, kPauseBeforeRetry);
    }
}

void WorldConnection::visit(const std::stop_token& stop, net::SocketTransport transport) {
    constexpr auto kServer = net::SocketTransport::kServer;
    WorldVisit visit{transport, kServer, ++visit_number_, "Visitor"};
    const auto started_at = Clock::now();
    auto moved_at = started_at;
    std::uint32_t polls = 0;

    for (TickClock clock{kPollsPerSecond, started_at}; !stop.stop_requested();) {
        std::this_thread::sleep_until(clock.next_step_at());
        const auto now = Clock::now();
        static_cast<void>(clock.take_due_steps(now));

        if (auto snapshot = visit.receive()) {
            report(ConnectionState::Connected, snapshot->avatars.size());
            avatars_.publish(*std::move(snapshot));
        }
        if (const auto place = visit.take_correction()) {
            corrections_.publish(*place);
        }
        if (!transport.take_departed().empty()) {
            report(ConnectionState::Lost);
            return;
        }
        if (!visit.is_joined() && now - started_at > kWelcomeTimeout) {
            report(ConnectionState::NoAnswer);
            return;
        }

        if (const auto* stance = stances_.take()) {
            stance_ = *stance;
        }
        if (stance_ && ++polls % kPollsPerMove == 0) {
            visit.stand(*stance_, std::chrono::duration<float>(now - moved_at).count(),
                        milliseconds_between(started_at, now));
            moved_at = now;
        }
        transport.flush();
    }
    visit.leave();
    transport.flush();
}

void WorldConnection::show_nobody() {
    AvatarSnapshot nobody;
    nobody.visit = ++visit_number_;
    avatars_.publish(std::move(nobody));
}

void WorldConnection::report(ConnectionState state, std::size_t others_in_view) {
    const ConnectionReport news{state, static_cast<std::uint32_t>(others_in_view)};
    if (logged_state_ != state) {
        logged_state_ = state;
        StartupLog::write(news.in_words());
    }
    report_->store(news);
}

void WorldConnection::pause(const std::stop_token& stop, std::chrono::milliseconds time) {
    std::mutex mutex;
    std::condition_variable_any stopped;
    std::unique_lock lock{mutex};
    stopped.wait_for(lock, stop, time, [] { return false; });
}

}  // namespace vw::client
