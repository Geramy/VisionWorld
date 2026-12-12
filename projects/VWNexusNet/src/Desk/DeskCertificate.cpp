#include <VWNexusNet/Desk/DeskCertificate.hpp>

#include <openssl/evp.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include <ctime>
#include <memory>
#include <string_view>

namespace vw::nexus {
namespace {

using Key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using Certificate = std::unique_ptr<X509, decltype(&X509_free)>;
using Extension = std::unique_ptr<X509_EXTENSION, decltype(&X509_EXTENSION_free)>;

constexpr std::string_view kPurpose = "Vision World desk";

bool add_name(X509* certificate) {
    auto* const name = X509_get_subject_name(certificate);
    return X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC,
                                      reinterpret_cast<const unsigned char*>(kPurpose.data()),
                                      static_cast<int>(kPurpose.size()), -1, 0) == 1 &&
           X509_set_issuer_name(certificate, name) == 1;
}

bool add_extension(X509* certificate, int kind, const char* value) {
    const Extension extension{X509V3_EXT_conf_nid(nullptr, nullptr, kind, value),
                              &X509_EXTENSION_free};
    return extension && X509_add_ext(certificate, extension.get(), -1) == 1;
}

/// It can sign no other certificate and belongs to a server of TLS.
bool add_limits(X509* certificate) {
    return add_extension(certificate, NID_basic_constraints, "critical,CA:FALSE") &&
           add_extension(certificate, NID_key_usage, "critical,digitalSignature") &&
           add_extension(certificate, NID_ext_key_usage, "critical,serverAuth");
}

bool is_for_a_desk(X509* certificate) {
    std::string name(kPurpose.size() + 2, '\0');
    const auto size = X509_NAME_get_text_by_NID(X509_get_subject_name(certificate), NID_commonName,
                                                name.data(), static_cast<int>(name.size()));
    constexpr auto kNeeded = EXFLAG_BCONS | EXFLAG_KUSAGE | EXFLAG_XKUSAGE;
    return size == static_cast<int>(kPurpose.size()) && name.starts_with(kPurpose) &&
           (X509_get_extension_flags(certificate) & (kNeeded | EXFLAG_CA | EXFLAG_INVALID)) ==
               kNeeded &&
           X509_get_key_usage(certificate) == KU_DIGITAL_SIGNATURE &&
           X509_get_extended_key_usage(certificate) == XKU_SSL_SERVER;
}

bool set_time(ASN1_TIME* time, DeskCertificate::TimePoint value) {
    return ASN1_TIME_set(time, std::chrono::system_clock::to_time_t(value)) != nullptr;
}

}  // namespace

std::string DeskCertificate::make(const lnsdk::Identity& owner, const PublicKey& key,
                                  TimePoint now) {
    const auto seed = owner.seed();
    const auto& bytes = key.bytes();
    const Key signer{
        EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed.data(), seed.size()),
        &EVP_PKEY_free};
    const Key subject{
        EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, bytes.data(), bytes.size()),
        &EVP_PKEY_free};
    const Certificate certificate{X509_new(), &X509_free};
    auto* const x509 = certificate.get();
    if (!signer || !subject || x509 == nullptr || X509_set_version(x509, X509_VERSION_3) != 1 ||
        ASN1_INTEGER_set(X509_get_serialNumber(x509), 1) != 1 ||
        !set_time(X509_getm_notBefore(x509), now - kLateClock) ||
        !set_time(X509_getm_notAfter(x509), now + kTime) || !add_name(x509) || !add_limits(x509) ||
        X509_set_pubkey(x509, subject.get()) != 1 || X509_sign(x509, signer.get(), nullptr) <= 0) {
        return {};
    }
    std::string der(static_cast<std::size_t>(i2d_X509(x509, nullptr)), '\0');
    auto* next = reinterpret_cast<unsigned char*>(der.data());
    static_cast<void>(i2d_X509(x509, &next));
    return der;
}

bool DeskCertificate::is_good(x509_st* certificate, const PublicKey& owner, TimePoint now) {
    const auto& bytes = owner.bytes();
    const Key signer{
        EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, bytes.data(), bytes.size()),
        &EVP_PKEY_free};
    // OpenSSL gives 0 for a time that it cannot read.
    auto time = std::chrono::system_clock::to_time_t(now);
    return signer && X509_verify(certificate, signer.get()) == 1 && is_for_a_desk(certificate) &&
           X509_cmp_time(X509_get0_notBefore(certificate), &time) < 0 &&
           X509_cmp_time(X509_get0_notAfter(certificate), &time) > 0;
}

bool DeskCertificate::is_good(const std::string& der, const PublicKey& owner, TimePoint now) {
    const auto* next = reinterpret_cast<const unsigned char*>(der.data());
    const Certificate certificate{d2i_X509(nullptr, &next, static_cast<long>(der.size())),
                                  &X509_free};
    return certificate && is_good(certificate.get(), owner, now);
}

}  // namespace vw::nexus
