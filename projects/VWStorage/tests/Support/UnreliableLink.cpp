#include "UnreliableLink.hpp"

#include <arpa/inet.h>
#include <libpq-fe.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <chrono>
#include <cstdlib>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace vw::storage {
namespace {

sockaddr_in local(std::uint16_t port) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return address;
}

bool send_all(int socket, const char* data, std::size_t size) {
    while (size > 0) {
        const auto sent = ::write(socket, data, size);
        if (sent <= 0) {
            return false;
        }
        data += sent;
        size -= static_cast<std::size_t>(sent);
    }
    return true;
}

}  // namespace

UnreliableLink::UnreliableLink(const std::string& server) {
    auto* options = PQconninfoParse(server.c_str(), nullptr);
    for (auto* option = options; option != nullptr && option->keyword != nullptr; ++option) {
        if (std::string_view{option->keyword} == "port" && option->val != nullptr) {
            server_port_ = static_cast<std::uint16_t>(std::strtoul(option->val, nullptr, 10));
        }
    }
    PQconninfoFree(options);
    listener_ = ::socket(AF_INET, SOCK_STREAM, 0);
    auto address = local(0);
    socklen_t size = sizeof(address);
    if (server_port_ == 0 || listener_ < 0 ||
        ::bind(listener_, reinterpret_cast<const sockaddr*>(&address), size) != 0 ||
        ::listen(listener_, 8) != 0 ||
        ::getsockname(listener_, reinterpret_cast<sockaddr*>(&address), &size) != 0) {
        throw std::runtime_error("Cannot make a link to the database");
    }
    port_ = ntohs(address.sin_port);
    thread_ = std::thread{[this] { work(); }};
}

UnreliableLink::~UnreliableLink() {
    is_stopping_ = true;
    thread_.join();
    ::close(listener_);
}

std::string UnreliableLink::address() const {
    return "host=127.0.0.1 sslmode=disable gssencmode=disable port=" + std::to_string(port_);
}

void UnreliableLink::lose_answer_to(const std::string& text) {
    const std::scoped_lock lock{mutex_};
    lost_answer_ = text;
}

void UnreliableLink::lose_question(const std::string& text) {
    const std::scoped_lock lock{mutex_};
    lost_question_ = text;
}

bool UnreliableLink::takes(std::string& wanted, const std::string& data) {
    const std::scoped_lock lock{mutex_};
    if (wanted.empty() || data.find(wanted) == std::string::npos) {
        return false;
    }
    wanted.clear();
    return true;
}

void UnreliableLink::work() {
    const auto close_pair = [](const Pair& pair) {
        ::close(pair.client);
        ::close(pair.server);
        return true;
    };
    while (!is_stopping_) {
        if (mood_ == Mood::Cut) {
            pairs_.remove_if(close_pair);
        }
        if (mood_ == Mood::Silent) {
            std::this_thread::sleep_for(std::chrono::milliseconds{2});
            continue;
        }
        std::vector<pollfd> sockets{{.fd = listener_, .events = POLLIN, .revents = 0}};
        for (const auto& pair : pairs_) {
            sockets.push_back({.fd = pair.client, .events = POLLIN, .revents = 0});
            sockets.push_back({.fd = pair.server, .events = POLLIN, .revents = 0});
        }
        if (::poll(sockets.data(), static_cast<nfds_t>(sockets.size()), 5) <= 0) {
            continue;
        }
        std::size_t at = 1;
        pairs_.remove_if([&](Pair& pair) {
            const auto has_question = sockets[at++].revents != 0;
            const auto has_answer = sockets[at++].revents != 0;
            const auto is_good = (!has_question || pass_on(pair, pair.client, pair.server)) &&
                                 (!has_answer || pass_on(pair, pair.server, pair.client));
            return !is_good && close_pair(pair);
        });
        if (sockets.front().revents != 0) {
            accept_client();
        }
    }
    pairs_.remove_if(close_pair);
}

void UnreliableLink::accept_client() {
    Pair pair;
    pair.client = ::accept(listener_, nullptr, nullptr);
    pair.server = ::socket(AF_INET, SOCK_STREAM, 0);
    const auto address = local(server_port_);
    if (mood_ != Mood::Good || pair.client < 0 ||
        ::connect(pair.server, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        ::close(pair.client);
        ::close(pair.server);
        return;
    }
    pairs_.push_back(pair);
}

bool UnreliableLink::pass_on(Pair& pair, int from, int to) {
    std::array<char, 65'536> buffer{};
    const auto size = ::read(from, buffer.data(), buffer.size());
    if (size <= 0 || (from == pair.server && pair.loses_answer)) {
        return false;
    }
    if (from == pair.client) {
        const std::string data{buffer.data(), static_cast<std::size_t>(size)};
        if (takes(lost_question_, data)) {
            return false;
        }
        pair.loses_answer = pair.loses_answer || takes(lost_answer_, data);
    }
    return send_all(to, buffer.data(), static_cast<std::size_t>(size));
}

}  // namespace vw::storage
