#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vw::nexus {

/// An IPv4 address inside the tunnel.
class TunnelAddress {
public:
    /// `number` is in host byte order.
    explicit TunnelAddress(std::uint32_t number) : number_(number) {}

    /// Takes "10.65.0.1" and, as Nexus writes it, "10.65.0.1/32".
    [[nodiscard]] static std::optional<TunnelAddress> parse(std::string_view text);

    [[nodiscard]] std::uint32_t number() const { return number_; }
    [[nodiscard]] std::string text() const;

    auto operator<=>(const TunnelAddress&) const = default;

private:
    std::uint32_t number_;
};

}  // namespace vw::nexus
