#pragma once

#include <VWPairing/Link/Frames.hpp>
#include <VWPairing/Link/LinkWord.hpp>
#include <VWPairing/Link/SealedLink.hpp>

#include <array>
#include <utility>

namespace vw::pairing {

/// A connection between two paired devices after the handshake.
template <typename Crypto>
class PairedConnection {
public:
    static constexpr std::size_t kLongest = 4096;

    PairedConnection(net::TcpConnection tcp, SealedLink<Crypto> link)
        : tcp_(std::move(tcp)), link_(std::move(link)) {
        tcp_.allow_frames_of(kLongest);
    }

    void say(LinkWord word) {
        const std::array<std::uint8_t, 1> text{static_cast<std::uint8_t>(word)};
        is_open_ = is_open_ && Frames::send(tcp_, link_.seal(text));
    }

    /// Takes in what has arrived.
    void advance() {
        if (!is_open_) {
            return;
        }
        auto heard = Frames::hear(tcp_);
        for (const auto& sealed : heard.messages) {
            const auto text = link_.open(sealed);
            const auto word = text ? read_word(*text) : std::nullopt;
            if (!word) {
                is_open_ = false;
                return;
            }
            is_removed_ |= *word == LinkWord::Removed;
        }
        is_open_ = heard.is_open && !is_removed_;
    }

    [[nodiscard]] bool is_open() const { return is_open_; }
    /// Whether the other side has shown that it is there now.
    [[nodiscard]] bool has_heard() const { return link_.has_heard(); }
    /// The other side has deleted the pair.
    [[nodiscard]] bool is_removed() const { return is_removed_; }

private:
    net::TcpConnection tcp_;
    SealedLink<Crypto> link_;
    bool is_open_ = true;
    bool is_removed_ = false;
};

}  // namespace vw::pairing
