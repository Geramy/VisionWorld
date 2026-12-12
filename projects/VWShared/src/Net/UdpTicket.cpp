#include <VWShared/Net/UdpTicket.hpp>

#include <stdlib.h>

namespace vw::net {

UdpTicket UdpTicket::random() {
    wire::UdpTicket ticket;
    arc4random_buf(&ticket, sizeof(ticket));
    return UdpTicket{ticket};
}

}  // namespace vw::net
