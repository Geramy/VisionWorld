#pragma once

#include <VWPairing/Exchange/Agreement.hpp>
#include <VWPairing/Exchange/ExchangeEnd.hpp>
#include <VWPairing/Exchange/ExchangeMessage.hpp>

namespace vw::pairing {

/// The phone's side of one exchange: the numeric comparison of Bluetooth LE Secure
/// Connections, with the number typed. It begins only when the person touches a button.
template <typename Crypto>
class PhonePairing {
public:
    static constexpr int kMostWrongNumbers = 3;

    enum class State { Waiting, AskingForNumber, WaitingForYes, Over };
    enum class Typed { Right, Wrong, Over };

    /// `crypto` must outlive this. `now` is in seconds.
    PhonePairing(const ICrypto<Crypto>& crypto, DeviceKind kind, double now)
        : crypto_(crypto), ends_at_(now + kExchangeSeconds), keys_(crypto.make_keys()) {
        said_.phone_kind = kind;
        said_.phone_open = keys_.open;
        said_.phone_nonce = crypto.random();
    }

    [[nodiscard]] Bytes begin() const {
        const std::array<std::uint8_t, 2> who{Transcript::kVersion,
                                              static_cast<std::uint8_t>(said_.phone_kind)};
        return ExchangeMessage::make(ExchangeStep::PhoneBegins, who, said_.phone_open);
    }

    /// What to send back, if anything. Anything unexpected ends the exchange.
    [[nodiscard]] std::optional<Bytes> hear(View message, double now) {
        if (is_over(now)) {
            return std::nullopt;
        }
        switch (next_) {
            case ExchangeStep::GlassesPromise:
                return hear_promise(message);
            case ExchangeStep::GlassesNonce:
                hear_nonce(message);
                return std::nullopt;
            default:
                hear_proof(message);
                return std::nullopt;
        }
    }

    /// The person typed this. Right puts what to send into `proof`.
    [[nodiscard]] Typed type(std::uint32_t number, Bytes& proof, double now) {
        if (is_over(now) || state_ != State::AskingForNumber) {
            return Typed::Over;
        }
        if (number != agreement_->number()) {
            if (++wrong_ < kMostWrongNumbers) {
                return Typed::Wrong;
            }
            finish(ExchangeEnd::Declined);
            return Typed::Over;
        }
        proof = ExchangeMessage::make(ExchangeStep::PhoneProof, agreement_->phone_proof());
        state_ = State::WaitingForYes;
        next_ = ExchangeStep::GlassesProof;
        return Typed::Right;
    }

    void stop() { finish(ExchangeEnd::Declined); }
    /// The connection is gone.
    void lose() { finish(ExchangeEnd::Lost); }

    [[nodiscard]] bool is_over(double now) {
        if (state_ != State::Over && now >= ends_at_) {
            finish(ExchangeEnd::TooLate);
        }
        return state_ == State::Over;
    }
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] ExchangeEnd end() const { return end_; }
    [[nodiscard]] int wrong_numbers() const { return wrong_; }
    /// Only once it ended with a pair.
    [[nodiscard]] std::optional<PairKeys> pair() const {
        return end_ == ExchangeEnd::Paired ? std::optional{agreement_->pair()} : std::nullopt;
    }

private:
    [[nodiscard]] std::optional<Bytes> hear_promise(View message) {
        const auto body = ExchangeMessage::read(message, ExchangeStep::GlassesPromise, 64);
        if (!body || bytes_at(*body, 0) == said_.phone_open) {
            finish(ExchangeEnd::Meddled);
            return std::nullopt;
        }
        said_.glasses_open = bytes_at(*body, 0);
        said_.commitment = bytes_at(*body, 32);
        next_ = ExchangeStep::GlassesNonce;
        return ExchangeMessage::make(ExchangeStep::PhoneNonce, said_.phone_nonce);
    }

    void hear_nonce(View message) {
        const auto body = ExchangeMessage::read(message, ExchangeStep::GlassesNonce, 32);
        if (body) {
            said_.glasses_nonce = bytes_at(*body, 0);
        }
        const auto secret = body && said_.keeps_commitment(crypto_)
                                ? crypto_.agree(keys_.secret, said_.glasses_open)
                                : std::nullopt;
        if (!secret) {
            finish(ExchangeEnd::Meddled);
            return;
        }
        agreement_.emplace(crypto_, said_, *secret);
        state_ = State::AskingForNumber;
        // Nothing may come before the number was typed.
        next_ = ExchangeStep::PhoneProof;
    }

    void hear_proof(View message) {
        const auto body = ExchangeMessage::read(message, ExchangeStep::GlassesProof, 32);
        const bool is_right = state_ == State::WaitingForYes && body &&
                              agreement_->is_glasses_proof(bytes_at(*body, 0));
        finish(is_right ? ExchangeEnd::Paired : ExchangeEnd::Meddled);
    }

    void finish(ExchangeEnd end) {
        if (state_ != State::Over) {
            state_ = State::Over;
            end_ = end;
        }
    }

    const ICrypto<Crypto>& crypto_;
    double ends_at_;
    KeyPair keys_;
    Transcript said_;
    std::optional<Agreement<Crypto>> agreement_;
    State state_ = State::Waiting;
    ExchangeStep next_ = ExchangeStep::GlassesPromise;
    ExchangeEnd end_ = ExchangeEnd::None;
    int wrong_ = 0;
};

}  // namespace vw::pairing
