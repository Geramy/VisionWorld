#pragma once

#include <VWPairing/Link/Frames.hpp>
#include <VWPairing/Link/LinkWord.hpp>
#include <VWPairing/Link/SealedLink.hpp>
#include <VWPairing/Typing/TextLimits.hpp>

#include <array>
#include <utility>
#include <vector>

namespace vw::pairing {

/// A connection between two paired devices after the handshake.
template <typename Crypto>
class PairedConnection {
public:
    static constexpr std::size_t kLongest = TextLimits::kMessage + SealedLink<Crypto>::kTagBytes;

    PairedConnection(net::TcpConnection tcp, SealedLink<Crypto> link)
        : tcp_(std::move(tcp)), link_(std::move(link)) {
        tcp_.allow_frames_of(kLongest);
    }

    void say(LinkWord word) {
        const std::array<std::uint8_t, 1> text{static_cast<std::uint8_t>(word)};
        say(text);
    }
    void say(View message) { is_open_ = is_open_ && Frames::send(tcp_, link_.seal(message)); }

    /// Takes in what has arrived.
    void advance() {
        if (!is_open_) {
            return;
        }
        auto heard = Frames::hear(tcp_);
        for (const auto& sealed : heard.messages) {
            auto text = link_.open(sealed);
            if (!text) {
                is_open_ = false;
                return;
            }
            if (text->size() == 1 && is_word(*text, LinkWord::Removed)) {
                is_removed_ = true;
            } else if (text->size() != 1 || !is_word(*text, LinkWord::Here)) {
                heard_.push_back(std::move(*text));
            }
        }
        // What the system did not take at once goes now.
        is_open_ = heard.is_open && !is_removed_ && tcp_.flush();
    }

    /// The messages since the last call that are more than Here and Removed. Whoever cannot
    /// read one has to end the connection.
    [[nodiscard]] std::vector<Bytes> take_heard() { return std::exchange(heard_, {}); }
    void end() { is_open_ = false; }

    [[nodiscard]] bool is_open() const { return is_open_; }
    /// Whether the other side has shown that it is there now.
    [[nodiscard]] bool has_heard() const { return link_.has_heard(); }
    /// The other side has deleted the pair.
    [[nodiscard]] bool is_removed() const { return is_removed_; }

private:
    net::TcpConnection tcp_;
    SealedLink<Crypto> link_;
    std::vector<Bytes> heard_;
    bool is_open_ = true;
    bool is_removed_ = false;
};

}  // namespace vw::pairing
