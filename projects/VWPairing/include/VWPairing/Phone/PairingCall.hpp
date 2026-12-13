#pragma once

#include <VWPairing/Exchange/ExchangeLimit.hpp>
#include <VWPairing/Exchange/PhonePairing.hpp>
#include <VWPairing/Link/Frames.hpp>
#include <VWPairing/Link/Knock.hpp>

#include <chrono>
#include <memory>
#include <utility>

namespace vw::pairing {

/// One try of the phone to pair with the glasses that the person touched. It never tries again
/// by itself: each try gives somebody in between one chance that nobody sees.
template <typename Crypto>
class PairingCall {
public:
    using Pairing = PhonePairing<Crypto>;

    struct Caller {
        const ICrypto<Crypto>& crypto;
        /// Of the page on which the person touched the glasses.
        ExchangeLimit& limit;
        DeviceKind kind;
    };

    /// Waits until the glasses answer or the time is over. Empty when they do not, or when the
    /// page has had its tries.
    [[nodiscard]] static std::unique_ptr<PairingCall> begin(const Caller& caller,
                                                            const net::SocketAddress& glasses,
                                                            std::chrono::milliseconds timeout,
                                                            double now) {
        if (!caller.limit.allows_one()) {
            return nullptr;
        }
        caller.limit.use();
        auto connection = net::TcpConnection::open(glasses, timeout);
        return connection ? std::unique_ptr<PairingCall>{new PairingCall(
                                caller, std::move(*connection), now)}
                          : nullptr;
    }

    void advance(double now) {
        const auto heard = Frames::hear(glasses_);
        for (const auto& message : heard.messages) {
            if (const auto reply = pairing_.hear(message, now)) {
                send(*reply);
            }
        }
        if (!heard.is_open) {
            pairing_.lose();
        }
        static_cast<void>(pairing_.is_over(now));
    }

    [[nodiscard]] typename Pairing::Typed type(std::uint32_t number, double now) {
        Bytes proof;
        const auto typed = pairing_.type(number, proof, now);
        if (typed == Pairing::Typed::Right) {
            send(proof);
        }
        return typed;
    }

    /// Ask it how far the pairing is and for the pair.
    [[nodiscard]] const Pairing& pairing() const { return pairing_; }

private:
    PairingCall(const Caller& caller, net::TcpConnection glasses, double now)
        : glasses_(std::move(glasses)), pairing_(caller.crypto, caller.kind, now) {
        glasses_.allow_frames_of(Knock::kLongest);
        send(Knock::make(Knock::Purpose::Pair, pairing_.begin()));
    }

    void send(View message) {
        if (!Frames::send(glasses_, message)) {
            pairing_.lose();
        }
    }

    net::TcpConnection glasses_;
    Pairing pairing_;
};

}  // namespace vw::pairing
