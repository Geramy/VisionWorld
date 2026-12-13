#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>
#include <VWPairing/Finding/DnsTask.hpp>
#include <VWShared/Net/SocketAddress.hpp>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::pairing {

/// Looks for glasses on the local network while the phone's app is open.
class Finder {
public:
    /// The network is not trusted, so it may claim only so many.
    static constexpr std::size_t kMost = 32;

    struct Glasses {
        /// See Announcement.
        Bytes said;
        net::SocketAddress address;
    };

    Finder();
    ~Finder();

    void start();
    void stop();
    void advance();

    [[nodiscard]] bool is_looking() const { return browse_.is_running(); }
    /// The person does not let the app look at their network.
    [[nodiscard]] bool is_refused() const { return is_refused_; }

    /// All that are there now and have told where they are.
    [[nodiscard]] std::vector<Glasses> glasses() const;

private:
    struct Place;

    static void on_browse(DNSServiceRef, DNSServiceFlags flags, std::uint32_t interface,
                          DNSServiceErrorType error, const char* name, const char* type,
                          const char* domain, void* self);

    DnsTask browse_;
    bool is_refused_ = false;
    /// Its answer comes while the system still uses the task.
    bool has_failed_ = false;
    /// By interface and name.
    std::map<std::pair<std::uint32_t, std::string>, std::unique_ptr<Place>> places_;
};

}  // namespace vw::pairing
