#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <algorithm>
#include <string_view>

namespace vw::pairing {

inline View view_of(std::string_view text) {
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

/// Puts parts behind each other. Only for parts whose lengths never change, except the last,
/// as nothing marks where one ends.
template <typename... Parts>
[[nodiscard]] Bytes join(const Parts&... parts) {
    Bytes all;
    const auto add = [&](View part) { all.insert(all.end(), part.begin(), part.end()); };
    (add(parts), ...);
    return all;
}

/// The 32 bytes that begin at `from`. The caller has checked the length.
[[nodiscard]] inline Bytes32 bytes_at(View data, std::size_t from) {
    Bytes32 out;
    std::ranges::copy(data.subspan(from, out.size()), out.begin());
    return out;
}

}  // namespace vw::pairing
