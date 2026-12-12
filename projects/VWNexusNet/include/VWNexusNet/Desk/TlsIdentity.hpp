#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <string>

struct ssl_ctx_st;
struct ssl_st;

namespace vw::nexus {

/// TLS with an OwnerCertificate instead of one from a certificate authority.
class TlsIdentity {
public:
    /// Makes a server show `certificate`, which has to be for `identity`. False when
    /// it is not, or OpenSSL refuses.
    [[nodiscard]] static bool show(ssl_ctx_st* server, const lnsdk::Identity& identity,
                                   const std::string& certificate);

    /// Whether the other side of a finished handshake proved to be the desk of `owner`.
    [[nodiscard]] static bool is_shown(ssl_st* connection, const PublicKey& owner);

    /// Leaves out every version of TLS that shows the certificate to others.
    [[nodiscard]] static bool require_tls13(ssl_ctx_st* context);
};

}  // namespace vw::nexus
