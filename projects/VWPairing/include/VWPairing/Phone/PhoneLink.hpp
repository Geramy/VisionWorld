#pragma once

#include <VWPairing/Exchange/PairKeys.hpp>
#include <VWPairing/Link/Handshake.hpp>
#include <VWPairing/Link/Knock.hpp>
#include <VWPairing/Link/PairedConnection.hpp>

#include <chrono>
#include <optional>
#include <utility>

namespace vw::pairing {

/// How the phone comes to glasses that it is paired with.
template <typename Crypto>
struct PhoneLink {
    /// Waits until the glasses answer or the time is over. Empty when they do not or are not
    /// those of this pair. That alone never means that the pair is gone, as anybody on the
    /// network can cause it.
    [[nodiscard]] static std::optional<PairedConnection<Crypto>> open(
        const ICrypto<Crypto>& crypto, const PairKeys& pair, const net::SocketAddress& glasses,
        std::chrono::milliseconds timeout) {
        auto connection = net::TcpConnection::open(glasses, timeout);
        if (!connection) {
            return std::nullopt;
        }
        connection->allow_frames_of(Knock::kLongest);
        Handshake<Crypto> handshake{crypto, pair.session};
        if (!Frames::send(*connection, Knock::make(Knock::Purpose::Link, handshake.begin()))) {
            return std::nullopt;
        }
        const auto answer = hear_one(*connection, timeout);
        auto link = answer ? handshake.finish(*answer) : std::nullopt;
        if (!link) {
            return std::nullopt;
        }
        std::optional<PairedConnection<Crypto>> paired{std::in_place, std::move(*connection),
                                                       std::move(*link)};
        paired->say(LinkWord::Here);
        return paired;
    }

private:
    [[nodiscard]] static std::optional<Bytes> hear_one(net::TcpConnection& from,
                                                       std::chrono::milliseconds timeout) {
        const auto until = std::chrono::steady_clock::now() + timeout;
        for (auto now = until - timeout; now < until; now = std::chrono::steady_clock::now()) {
            from.wait(std::chrono::duration_cast<std::chrono::milliseconds>(until - now));
            const auto heard = Frames::hear(from);
            if (heard.messages.size() == 1) {
                return heard.messages[0];
            }
            if (!heard.messages.empty() || !heard.is_open) {
                return std::nullopt;
            }
        }
        return std::nullopt;
    }
};

}  // namespace vw::pairing
