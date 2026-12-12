#include <VWNexusNet/Keeper/KeeperServer.hpp>

#include <VWNexusNet/Keeper/LocalSocket.hpp>
#include <VWNexusNet/Keeper/LocalTalk.hpp>

#include <poll.h>

#include <algorithm>
#include <utility>

namespace vw::nexus {
namespace {

constexpr std::chrono::milliseconds kMoment{50};
/// The request of an honest program is there when its connection is.
constexpr std::chrono::milliseconds kTimeToTalk{500};

}  // namespace

KeeperServer::KeeperServer(const std::filesystem::path& path, const KeeperRights& rights,
                           Answer answer)
    : rights_(rights),
      answer_(std::move(answer)),
      listener_(LocalSocket::listen(path)),
      thread_([this](const std::stop_token& stop) { work(stop); }) {}

void KeeperServer::work(const std::stop_token& stop) {
    while (!stop.stop_requested()) {
        if (const auto connection = LocalSocket::accept(listener_)) {
            serve(*connection);
        } else {
            listener_.wait_for(POLLIN, kMoment);
        }
    }
}

void KeeperServer::serve(const net::Socket& connection) {
    const auto user = LocalSocket::user_of(connection);
    if (!user || (*user != rights_.desk && *user != rights_.world)) {
        return;
    }
    const auto now = [] { return std::chrono::steady_clock::now(); };
    const auto heard = LocalTalk::hear(connection, KeeperRequest::kBytes, now() + kTimeToTalk);
    if (!heard || heard->size() != KeeperRequest::kBytes) {
        return;
    }
    KeeperRequest::Bytes bytes;
    std::ranges::copy(*heard, bytes.begin());
    const auto request = KeeperRequest::parse(bytes);
    if (request && rights_.allow(*user, request->wish)) {
        static_cast<void>(LocalTalk::say(connection, answer_(*request), now() + kTimeToTalk));
    }
}

}  // namespace vw::nexus
