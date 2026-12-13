#include <VWPairing/Finding/HomeAddress.hpp>

#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>

#include <memory>
#include <string_view>

namespace vw::pairing {

std::vector<HomeAddress> HomeAddress::all() {
    std::vector<HomeAddress> found;
    ifaddrs* first = nullptr;
    if (::getifaddrs(&first) != 0) {
        return found;
    }
    const std::unique_ptr<ifaddrs, decltype(&::freeifaddrs)> list{first, &::freeifaddrs};
    for (const auto* each = first; each != nullptr; each = each->ifa_next) {
        if (each->ifa_addr != nullptr && each->ifa_addr->sa_family == AF_INET &&
            (each->ifa_flags & IFF_UP) != 0 && std::string_view{each->ifa_name}.starts_with("en")) {
            found.push_back({::if_nametoindex(each->ifa_name),
                             reinterpret_cast<const sockaddr_in*>(each->ifa_addr)->sin_addr.s_addr});
        }
    }
    return found;
}

}  // namespace vw::pairing
