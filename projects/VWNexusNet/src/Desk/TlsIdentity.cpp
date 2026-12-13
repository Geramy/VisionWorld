#include <VWNexusNet/Desk/TlsIdentity.hpp>

#include <VWNexusNet/Identity/OwnerCertificate.hpp>

#include <openssl/evp.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <ranges>
#include <vector>

namespace vw::nexus {
namespace {

using Certificate = std::unique_ptr<X509, decltype(&X509_free)>;

/// All that stand in `der`, one behind the other. Empty when anything else is there.
std::vector<Certificate> parts_of(const std::string& der) {
    std::vector<Certificate> parts;
    const auto* next = reinterpret_cast<const unsigned char*>(der.data());
    for (const auto* const end = next + der.size(); next != end;) {
        parts.emplace_back(d2i_X509(nullptr, &next, static_cast<long>(end - next)), &X509_free);
        if (!parts.back()) {
            return {};
        }
    }
    return parts;
}

}  // namespace

bool TlsIdentity::show(ssl_ctx_st* server, const lnsdk::Identity& identity,
                       const std::string& certificate) {
    const auto seed = identity.seed();
    const std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key{
        EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed.data(), seed.size()),
        &EVP_PKEY_free};
    const auto parts = parts_of(certificate);
    if (!key || parts.empty() || SSL_CTX_use_certificate(server, parts.front().get()) != 1 ||
        SSL_CTX_use_PrivateKey(server, key.get()) != 1 || SSL_CTX_clear_chain_certs(server) != 1) {
        return false;
    }
    return std::ranges::all_of(parts | std::views::drop(1), [&](const auto& part) {
               return SSL_CTX_add1_chain_cert(server, part.get()) == 1;
           }) &&
           SSL_CTX_check_private_key(server) == 1;
}

// The handshake itself proves that the other side has the key in the certificate.
bool TlsIdentity::is_shown(ssl_st* connection, const PublicKey& owner) {
    const auto* const shown = SSL_get_peer_cert_chain(connection);
    std::string der;
    for (int at = 0; at < sk_X509_num(shown) && der.size() <= OwnerCertificate::kMaxBytes; ++at) {
        unsigned char* bytes = nullptr;
        const auto size = i2d_X509(sk_X509_value(shown, at), &bytes);
        if (size <= 0) {
            return false;
        }
        der.append(reinterpret_cast<const char*>(bytes), static_cast<std::size_t>(size));
        OPENSSL_free(bytes);
    }
    return OwnerCertificate::holder_of(der, owner, OwnerCertificate::Purpose::Desk,
                                       std::chrono::system_clock::now())
        .has_value();
}

bool TlsIdentity::require_tls13(ssl_ctx_st* context) {
    return SSL_CTX_set_min_proto_version(context, TLS1_3_VERSION) == 1;
}

}  // namespace vw::nexus
