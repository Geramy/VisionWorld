#include <VWShared/Net/UdpTicket.hpp>

#ifdef _WIN32
#include <cstdint>
#include <cstring>
#include <random>
#else
#include <stdlib.h>
#endif

namespace vw::net {

UdpTicket UdpTicket::random() {
    wire::UdpTicket ticket;
#ifdef _WIN32
    std::random_device rng;
    auto* out = reinterpret_cast<unsigned char*>(&ticket);
    std::size_t off = 0;
    while (off < sizeof(ticket)) {
        const std::uint32_t word = rng();
        const std::size_t take = (sizeof(ticket) - off < sizeof(word)) ? (sizeof(ticket) - off) : sizeof(word);
        std::memcpy(out + off, &word, take);
        off += take;
    }
#else
    arc4random_buf(&ticket, sizeof(ticket));
#endif
    return UdpTicket{ticket};
}

}  // namespace vw::net
