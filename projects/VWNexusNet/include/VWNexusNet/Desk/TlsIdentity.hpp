#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

struct ssl_ctx_st;
struct ssl_st;

namespace vw::nexus {

/// TLS without a certificate authority: the server's certificate holds its
/// identity, and the app knows the one to expect.
class TlsIdentity {
public:
    /// Makes a server show `identity`. False when OpenSSL refuses.
    [[nodiscard]] static bool show(ssl_ctx_st* server, const lnsdk::Identity& identity);

    /// Whether the other side of a finished handshake proved to be `expected`.
    [[nodiscard]] static bool is_shown(ssl_st* connection, const PublicKey& expected);

    /// Leaves out every version of TLS that shows the certificate to others.
    [[nodiscard]] static bool require_tls13(ssl_ctx_st* context);
};

}  // namespace vw::nexus
