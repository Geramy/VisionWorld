#pragma once

#include <VWPairing/Exchange/GlassesPairing.hpp>
#include <VWPairing/Link/Frames.hpp>

#include <utility>

namespace vw::pairing {

/// The pairing page of the glasses with the one phone that is at it.
template <typename Crypto>
class PairingDesk {
public:
    /// Who a pair is with, as far as the glasses can know.
    struct Phone {
        PairKeys keys;
        DeviceKind kind;
    };

    /// `crypto` must outlive this.
    explicit PairingDesk(const ICrypto<Crypto>& crypto) : crypto_(crypto) {}

    PairingDesk(const PairingDesk&) = delete;
    PairingDesk& operator=(const PairingDesk&) = delete;

    /// Only when the person opens it, as each opening allows a few exchanges.
    void open() {
        limit_.page_opened();
        is_open_ = true;
        end_ = ExchangeEnd::None;
    }
    /// The same as a no.
    void close(double now) {
        static_cast<void>(answer(false, now));
        visit_.reset();
        is_open_ = false;
    }
    /// Whether a phone may come now.
    [[nodiscard]] bool is_open() const { return is_open_ && limit_.allows_one(); }

    /// Whether only opening the page again lets another phone come.
    [[nodiscard]] bool is_used_up() const { return !visit_ && !limit_.allows_one(); }

    /// A phone that came while another is there has to go.
    void begin(net::TcpConnection phone, View first, double now) {
        if (!is_open() || visit_) {
            return;
        }
        visit_.emplace(std::move(phone), crypto_, limit_, now);
        end_ = ExchangeEnd::None;
        hear(first, now);
        finish_if_over(now);
    }

    void advance(double now) {
        if (!visit_) {
            return;
        }
        const auto heard = Frames::hear(visit_->phone);
        for (const auto& message : heard.messages) {
            hear(message, now);
        }
        if (!heard.is_open) {
            visit_->pairing.lose();
        }
        finish_if_over(now);
    }

    /// For the person to compare, 6 digits. Empty while there is nothing to compare.
    [[nodiscard]] std::optional<std::uint32_t> number() const {
        return visit_ && visit_->pairing.state() == GlassesPairing<Crypto>::State::ShowingNumber
                   ? std::optional{visit_->pairing.number()}
                   : std::nullopt;
    }

    /// The person says whether their own phone calls the number right. Returns the new pair.
    [[nodiscard]] std::optional<Phone> answer(bool is_right, double now) {
        if (!visit_) {
            return std::nullopt;
        }
        std::optional<Phone> paired;
        if (const auto proof = visit_->pairing.answer(is_right, now)) {
            static_cast<void>(Frames::send(visit_->phone, *proof));
            paired = {*visit_->pairing.pair(), visit_->pairing.phone_kind()};
        }
        finish_if_over(now);
        return paired;
    }

    /// How the last exchange ended.
    [[nodiscard]] ExchangeEnd end() const { return end_; }

private:
    struct Visit {
        Visit(net::TcpConnection from, const ICrypto<Crypto>& crypto, ExchangeLimit& limit, double now)
            : phone(std::move(from)), pairing(crypto, limit, now) {}

        net::TcpConnection phone;
        GlassesPairing<Crypto> pairing;
    };

    void hear(View message, double now) {
        if (const auto reply = visit_->pairing.hear(message, now)) {
            if (!Frames::send(visit_->phone, *reply)) {
                visit_->pairing.lose();
            }
        }
    }

    void finish_if_over(double now) {
        if (visit_ && visit_->pairing.is_over(now)) {
            end_ = visit_->pairing.end();
            visit_.reset();
        }
    }

    const ICrypto<Crypto>& crypto_;
    ExchangeLimit limit_;
    std::optional<Visit> visit_;
    ExchangeEnd end_ = ExchangeEnd::None;
    bool is_open_ = false;
};

}  // namespace vw::pairing
