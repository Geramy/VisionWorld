#include <VWNexusNet/Desk/TlsIdentity.hpp>

#include <VWNexusNet/Identity/OwnerCertificate.hpp>

#include <openssl/evp.h>
#include <openssl/ssl.h>

#include <memory>

namespace vw::nexus {

bool TlsIdentity::show(ssl_ctx_st* server, const lnsdk::Identity& identity,
                       const std::string& certificate) {
    const auto seed = identity.seed();
    const std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key{
        EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed.data(), seed.size()),
        &EVP_PKEY_free};
    return key &&
           SSL_CTX_use_certificate_ASN1(
               server, static_cast<int>(certificate.size()),
               reinterpret_cast<const unsigned char*>(certificate.data())) == 1 &&
           SSL_CTX_use_PrivateKey(server, key.get()) == 1 &&
           SSL_CTX_check_private_key(server) == 1;
}

// The handshake itself proves that the other side has the key in the certificate.
bool TlsIdentity::is_shown(ssl_st* connection, const PublicKey& owner) {
    auto* const certificate = SSL_get0_peer_certificate(connection);
    return certificate != nullptr &&
           OwnerCertificate::is_good(certificate, owner, OwnerCertificate::Purpose::Desk,
                                     std::chrono::system_clock::now());
}

bool TlsIdentity::require_tls13(ssl_ctx_st* context) {
    return SSL_CTX_set_min_proto_version(context, TLS1_3_VERSION) == 1;
}

}  // namespace vw::nexus
