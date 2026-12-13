#include <VWClient/Net/PathWatch.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>

#include <string_view>
#include <utility>

#if !__has_feature(objc_arc)
#error "Without automatic reference counting the app leaks memory."
#endif

namespace vw::client {
namespace {

/// The part of an IPv6 address that names the network. The rest changes by itself.
constexpr std::size_t kNetworkBytes = 8;

void append_address(std::string& way, const sockaddr& address) {
    if (address.sa_family == AF_INET) {
        const auto& host = reinterpret_cast<const sockaddr_in&>(address).sin_addr;
        way.append(reinterpret_cast<const char*>(&host), sizeof(host));
    } else if (address.sa_family == AF_INET6) {
        const auto& host = reinterpret_cast<const sockaddr_in6&>(address).sin6_addr;
        if (!IN6_IS_ADDR_LINKLOCAL(&host)) {
            way.append(reinterpret_cast<const char*>(&host), kNetworkBytes);
        }
    }
}

/// The interface that the system prefers, and its place in the network.
std::string way_of(nw_path_t path) {
    __block std::string way;
    nw_path_enumerate_interfaces(path, ^bool(nw_interface_t interface) {
        way = nw_interface_get_name(interface);
        return false;
    });
    const auto name = way;
    ifaddrs* addresses = nullptr;
    if (::getifaddrs(&addresses) != 0) {
        return way;
    }
    for (const auto* entry = addresses; entry != nullptr; entry = entry->ifa_next) {
        if (entry->ifa_addr != nullptr && name == entry->ifa_name) {
            append_address(way, *entry->ifa_addr);
        }
    }
    ::freeifaddrs(addresses);
    return way;
}

}  // namespace

PathWatch::PathWatch(std::function<void()> on_another)
    : on_another_(std::move(on_another)), monitor_(nw_path_monitor_create()) {
    const auto queue = dispatch_queue_create("world.vision.path", DISPATCH_QUEUE_SERIAL);
    nw_path_monitor_set_queue(monitor_, queue);
    nw_path_monitor_set_update_handler(monitor_, ^(nw_path_t path) { look_at(path); });
    nw_path_monitor_start(monitor_);
}

PathWatch::~PathWatch() { nw_path_monitor_cancel(monitor_); }

// While there is no way at all nothing can be opened, and the same one may come back.
void PathWatch::look_at(nw_path_t path) {
    if (nw_path_get_status(path) != nw_path_status_satisfied) {
        return;
    }
    auto way = way_of(path);
    const auto before = std::exchange(way_, way);
    if (!before.empty() && before != way) {
        StartupLog::write("The network is another one");
        on_another_();
    }
}

}  // namespace vw::client
