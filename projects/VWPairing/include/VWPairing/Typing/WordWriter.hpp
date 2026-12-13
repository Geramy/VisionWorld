#pragma once

#include <VWPairing/Crypto/Join.hpp>
#include <VWPairing/Link/LinkWord.hpp>

#include <cstdint>
#include <string_view>

namespace vw::pairing {

/// Writes a message between two paired devices. Numbers begin with their lowest byte.
class WordWriter {
public:
    explicit WordWriter(LinkWord word) : bytes_{static_cast<std::uint8_t>(word)} {}

    WordWriter& number(std::uint32_t value) {
        for (int i = 0; i < 4; ++i) {
            bytes_.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        }
        return *this;
    }
    WordWriter& byte(std::uint8_t value) {
        bytes_.push_back(value);
        return *this;
    }
    WordWriter& text(std::string_view text) {
        const auto view = view_of(text);
        bytes_.insert(bytes_.end(), view.begin(), view.end());
        return *this;
    }

    [[nodiscard]] const Bytes& bytes() const { return bytes_; }

private:
    Bytes bytes_;
};

}  // namespace vw::pairing
