#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <string>
#include <string_view>

namespace vw::pairing {

inline Bytes from_hex(std::string_view text) {
    Bytes bytes;
    for (std::size_t i = 0; i + 1 < text.size(); i += 2) {
        bytes.push_back(static_cast<std::uint8_t>(std::stoi(std::string{text.substr(i, 2)}, nullptr, 16)));
    }
    return bytes;
}

inline Bytes32 key_from_hex(std::string_view text) {
    const auto bytes = from_hex(text);
    Bytes32 key{};
    std::copy_n(bytes.begin(), std::min(bytes.size(), key.size()), key.begin());
    return key;
}

}  // namespace vw::pairing
