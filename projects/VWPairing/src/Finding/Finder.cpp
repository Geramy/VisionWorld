#include <VWPairing/Finding/Finder.hpp>

#include <VWPairing/Finding/Announcer.hpp>

#include <arpa/inet.h>

namespace vw::pairing {

/// One announcement: first its text and port are asked for, then the address of its host.
struct Finder::Place {
    DnsTask resolve;
    DnsTask look_up;
    Bytes said;
    std::uint16_t port = 0;
    std::optional<net::SocketAddress> address;

    static void on_resolve(DNSServiceRef, DNSServiceFlags, std::uint32_t interface,
                           DNSServiceErrorType error, const char*, const char* host,
                           std::uint16_t port, std::uint16_t length, const unsigned char* text,
                           void* self) {
        if (error != kDNSServiceErr_NoError) {
            return;
        }
        auto& place = *static_cast<Place*>(self);
        std::uint8_t size = 0;
        const auto* value = static_cast<const std::uint8_t*>(
            TXTRecordGetValuePtr(length, text, Announcer::kKey, &size));
        place.said = value != nullptr ? Bytes{value, value + size} : Bytes{};
        place.port = ntohs(port);
        place.look_up.start([&](DNSServiceRef* task) {
            return DNSServiceGetAddrInfo(task, 0, interface, kDNSServiceProtocol_IPv4, host,
                                         &on_address, self);
        });
    }

    static void on_address(DNSServiceRef, DNSServiceFlags flags, std::uint32_t,
                           DNSServiceErrorType error, const char*, const sockaddr* address,
                           std::uint32_t, void* self) {
        if (error != kDNSServiceErr_NoError || (flags & kDNSServiceFlagsAdd) == 0 ||
            address->sa_family != AF_INET) {
            return;
        }
        auto& place = *static_cast<Place*>(self);
        const auto host = ntohl(reinterpret_cast<const sockaddr_in*>(address)->sin_addr.s_addr);
        place.address = net::SocketAddress::from_ipv4(host, place.port);
    }
};

Finder::Finder() = default;
Finder::~Finder() = default;

void Finder::start() {
    stop();
    browse_.start([this](DNSServiceRef* task) {
        const auto error = DNSServiceBrowse(task, 0, 0, Announcer::kService, "local.", &on_browse, this);
        is_refused_ = error == kDNSServiceErr_PolicyDenied;
        return error;
    });
}

void Finder::stop() {
    browse_.stop();
    places_.clear();
}

void Finder::advance() {
    browse_.advance();
    if (std::exchange(has_failed_, false)) {
        stop();
    }
    for (const auto& [key, place] : places_) {
        place->resolve.advance();
        place->look_up.advance();
    }
}

void Finder::on_browse(DNSServiceRef, DNSServiceFlags flags, std::uint32_t interface,
                       DNSServiceErrorType error, const char* name, const char* type,
                       const char* domain, void* self) {
    auto& finder = *static_cast<Finder*>(self);
    finder.is_refused_ = error == kDNSServiceErr_PolicyDenied;
    if (error != kDNSServiceErr_NoError) {
        finder.has_failed_ = true;
        return;
    }
    auto& places = finder.places_;
    const std::pair key{interface, std::string{name}};
    if ((flags & kDNSServiceFlagsAdd) == 0) {
        places.erase(key);
        return;
    }
    if (places.size() >= kMost || places.contains(key)) {
        return;
    }
    auto& place = *places.emplace(key, std::make_unique<Place>()).first->second;
    place.resolve.start([&](DNSServiceRef* task) {
        return DNSServiceResolve(task, 0, interface, name, type, domain, &Place::on_resolve, &place);
    });
}

std::vector<Finder::Glasses> Finder::glasses() const {
    std::vector<Glasses> found;
    for (const auto& [key, place] : places_) {
        // Glasses in the same home are never on the internet, whatever somebody announces.
        if (place->address && place->address->is_private()) {
            found.push_back({place->said, *place->address});
        }
    }
    return found;
}

}  // namespace vw::pairing
