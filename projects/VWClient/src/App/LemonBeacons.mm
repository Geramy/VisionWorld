#import <VWClient/App/LemonBeacons.h>

#include <VWClient/App/AppText.hpp>
#include <VWShared/Net/ArrivedDatagrams.hpp>
#include <VWShared/Net/Socket.hpp>

#include <optional>
#include <system_error>

@implementation VWLemonBeacons {
    std::optional<vw::net::Socket> _socket;
}

- (instancetype)initWithPort:(uint16_t)port {
    self = [super init];
    if (self) {
        try {
            _socket.emplace(vw::net::Socket::open(AF_INET, SOCK_DGRAM));
            // Other apps on the same machine may also listen for Lemonade.
            _socket->set_option(SOL_SOCKET, SO_REUSEPORT, 1);
            _socket->bind(vw::net::SocketAddress::from_ipv4(0, port));
        } catch (const std::system_error&) {
            return nil;
        }
    }
    return self;
}

- (void)receive:(void (^)(NSString*, NSData*))take {
    vw::net::ArrivedDatagrams batch;
    const auto count = batch.take(_socket->descriptor());
    for (std::size_t i = 0; i < count; ++i) {
        const auto bytes = batch.bytes(i);
        if (bytes.size() <= vw::packets::kMaxDatagramBytes && batch.from(i).is_private()) {
            take(vw::client::app_text(batch.from(i).host()),
                 [NSData dataWithBytes:bytes.data() length:bytes.size()]);
        }
    }
}

@end
