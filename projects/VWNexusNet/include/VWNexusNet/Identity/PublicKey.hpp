#pragma once

#include <VWShared/Core/DeviceKey.hpp>

#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vw::nexus {

/// Says who a device or a server is: an Ed25519 public key.
class PublicKey {
public:
    using Bytes = DeviceKey;

    explicit PublicKey(const Bytes& bytes) : bytes_(bytes) {}

    /// Reads what text() wrote. Nexus writes "ed25519:" in front of it.
    [[nodiscard]] static std::optional<PublicKey> parse(std::string_view text);

    [[nodiscard]] const Bytes& bytes() const { return bytes_; }
    [[nodiscard]] std::string text() const;

    /// Names the key where the key itself should not be shown, such as in a log.
    [[nodiscard]] std::string fingerprint() const;

    auto operator<=>(const PublicKey&) const = default;

private:
    Bytes bytes_;
};

}  // namespace vw::nexus
