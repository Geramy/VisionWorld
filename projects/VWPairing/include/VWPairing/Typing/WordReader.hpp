#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace vw::pairing {

/// Reads what WordWriter wrote. When anything is missing it only says so at the end.
class WordReader {
public:
    explicit WordReader(View message) : left_(message.subspan(1)) {}

    [[nodiscard]] std::uint32_t number() {
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            value |= std::uint32_t{byte()} << (8 * i);
        }
        return value;
    }
    [[nodiscard]] std::uint8_t byte() {
        if (left_.empty()) {
            is_good_ = false;
            return 0;
        }
        const auto value = left_[0];
        left_ = left_.subspan(1);
        return value;
    }
    [[nodiscard]] std::string text(std::size_t length, std::size_t most) {
        if (length > left_.size() || length > most) {
            is_good_ = false;
            return {};
        }
        const std::string text{left_.begin(), left_.begin() + static_cast<std::ptrdiff_t>(length)};
        left_ = left_.subspan(length);
        return text;
    }
    /// All that is left.
    [[nodiscard]] std::string rest(std::size_t most) { return text(left_.size(), most); }

    /// Whether everything was there and nothing is left.
    [[nodiscard]] bool is_over() const { return is_good_ && left_.empty(); }

private:
    View left_;
    bool is_good_ = true;
};

}  // namespace vw::pairing
