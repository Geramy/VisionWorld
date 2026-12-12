#include <VWNexusNet/Keeper/KeeperClient.hpp>

#include <VWNexusNet/Keeper/LocalSocket.hpp>
#include <VWNexusNet/Keeper/LocalTalk.hpp>

#include <stdexcept>
#include <string_view>

namespace vw::nexus {

std::optional<std::string> KeeperClient::ask(const KeeperRequest& request) const {
    const auto deadline = std::chrono::steady_clock::now() + timeout_;
    try {
        const auto connection = LocalSocket::connect(path_);
        const auto bytes = request.bytes();
        const std::string_view message{reinterpret_cast<const char*>(bytes.data()), bytes.size()};
        if (!LocalTalk::say(connection, message, deadline)) {
            return std::nullopt;
        }
        auto answer = LocalTalk::hear(connection, KeeperRequest::kMaxAnswerBytes, deadline);
        return answer && !answer->empty() ? std::move(answer) : std::nullopt;
    } catch (const std::runtime_error&) {
        return std::nullopt;
    }
}

std::string KeeperClient::require(const KeeperRequest& request, const char* what) const {
    auto answer = ask(request);
    if (!answer) {
        throw std::runtime_error(std::string{"the keeper of the group gives no "} + what);
    }
    return *std::move(answer);
}

}  // namespace vw::nexus
