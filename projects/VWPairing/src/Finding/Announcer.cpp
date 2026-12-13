#include <VWPairing/Finding/Announcer.hpp>

#include <arpa/inet.h>

namespace vw::pairing {
namespace {

constexpr std::uint32_t kSecondsValid = 120;

void on_record(DNSServiceRef, DNSRecordRef, DNSServiceFlags, DNSServiceErrorType, void*) {}
void on_service(DNSServiceRef, DNSServiceFlags, DNSServiceErrorType, const char*, const char*,
                const char*, void*) {}

}  // namespace

bool Announcer::register_addresses(const std::string& host) {
    bool is_any = false;
    for (const auto& address : addresses_) {
        DNSRecordRef record = nullptr;
        is_any |= DNSServiceRegisterRecord(task_.get(), &record, kDNSServiceFlagsUnique,
                                           address.interface, host.c_str(), kDNSServiceType_A,
                                           kDNSServiceClass_IN, sizeof(address.ipv4), &address.ipv4,
                                           kSecondsValid, &on_record, nullptr) == kDNSServiceErr_NoError;
    }
    return is_any;
}

bool Announcer::say(View said, const std::string& name, std::uint16_t port) {
    stop();
    addresses_ = HomeAddress::all();
    const auto host = name + ".local.";
    if (!task_.start([](DNSServiceRef* task) { return DNSServiceCreateConnection(task); }) ||
        !register_addresses(host)) {
        stop();
        return false;
    }
    TXTRecordRef text;
    TXTRecordCreate(&text, 0, nullptr);
    TXTRecordSetValue(&text, kKey, static_cast<std::uint8_t>(said.size()), said.data());
    service_ = task_.get();
    const auto error = DNSServiceRegister(&service_, kDNSServiceFlagsShareConnection, 0, name.c_str(),
                                          kService, "local.", host.c_str(), htons(port),
                                          TXTRecordGetLength(&text), TXTRecordGetBytesPtr(&text),
                                          &on_service, nullptr);
    TXTRecordDeallocate(&text);
    if (error != kDNSServiceErr_NoError) {
        service_ = nullptr;
        stop();
    }
    return error == kDNSServiceErr_NoError;
}

void Announcer::stop() {
    if (service_ != nullptr) {
        DNSServiceRefDeallocate(service_);
        service_ = nullptr;
    }
    task_.stop();
}

}  // namespace vw::pairing
