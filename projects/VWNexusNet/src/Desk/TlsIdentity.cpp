#include <VWNexusNet/Desk/TlsIdentity.hpp>

#include <openssl/evp.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

#include <memory>

namespace vw::nexus {
namespace {

using Key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using Certificate = std::unique_ptr<X509, decltype(&X509_free)>;

/// Nobody reads it: the key is what counts.
constexpr const char* kName = "vision-world";

Certificate self_signed(EVP_PKEY* key) {
    Certificate certificate{X509_new(), &X509_free};
    auto* const x509 = certificate.get();
    auto* const name = x509 == nullptr ? nullptr : X509_get_subject_name(x509);
    const auto is_made =
        name != nullptr && X509_set_version(x509, X509_VERSION_3) == 1 &&
        ASN1_INTEGER_set(X509_get_serialNumber(x509), 1) == 1 &&
        ASN1_TIME_set_string(X509_getm_notBefore(x509), "20260101000000Z") == 1 &&
        ASN1_TIME_set_string(X509_getm_notAfter(x509), "99991231235959Z") == 1 &&
        X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC,
                                   reinterpret_cast<const unsigned char*>(kName), -1, -1, 0) == 1 &&
        X509_set_issuer_name(x509, name) == 1 && X509_set_pubkey(x509, key) == 1 &&
        X509_sign(x509, key, nullptr) > 0;
    return is_made ? std::move(certificate) : Certificate{nullptr, &X509_free};
}

}  // namespace

bool TlsIdentity::show(ssl_ctx_st* server, const lnsdk::Identity& identity) {
    const auto seed = identity.seed();
    const Key key{EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed.data(), seed.size()),
                  &EVP_PKEY_free};
    const auto certificate = key ? self_signed(key.get()) : Certificate{nullptr, &X509_free};
    return certificate && SSL_CTX_use_certificate(server, certificate.get()) == 1 &&
           SSL_CTX_use_PrivateKey(server, key.get()) == 1;
}

bool TlsIdentity::is_shown(ssl_st* connection, const PublicKey& expected) {
    const auto* const certificate = SSL_get0_peer_certificate(connection);
    auto* const key = certificate == nullptr ? nullptr : X509_get0_pubkey(certificate);
    PublicKey::Bytes shown{};
    auto size = shown.size();
    return key != nullptr && EVP_PKEY_get_id(key) == EVP_PKEY_ED25519 &&
           EVP_PKEY_get_raw_public_key(key, shown.data(), &size) == 1 && size == shown.size() &&
           PublicKey{shown} == expected;
}

bool TlsIdentity::require_tls13(ssl_ctx_st* context) {
    return SSL_CTX_set_min_proto_version(context, TLS1_3_VERSION) == 1;
}

}  // namespace vw::nexus
