#pragma once

#include <VWSchemas/transport/UdpTicket_generated.h>

#include <compare>
#include <cstdint>

namespace vw::net {

/// A secret that ties datagrams to a TCP connection. Whoever does not know it
/// cannot send as someone else.
class UdpTicket {
public:
    /// One that nobody can guess.
    [[nodiscard]] static UdpTicket random();

    explicit UdpTicket(const wire::UdpTicket& ticket) : high_(ticket.high()), low_(ticket.low()) {}

    [[nodiscard]] wire::UdpTicket to_wire() const { return {high_, low_}; }

    auto operator<=>(const UdpTicket&) const = default;

private:
    std::uint64_t high_;
    std::uint64_t low_;
};

}  // namespace vw::net
