#include <VWNexusNet/Identity/OwnerCertificate.hpp>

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

using Purpose = OwnerCertificate::Purpose;

/// What a certificate says about its purpose, in the two places where X.509 has room
/// for it. No two purposes share either.
struct Wording {
    std::string_view name;
    const char* usage;
    std::uint32_t usage_bit;
};

constexpr Wording wording_of(Purpose purpose) {
    switch (purpose) {
        case Purpose::Desk:
            return {"Vision World desk", "critical,serverAuth", XKU_SSL_SERVER};
        case Purpose::World:
            return {"Vision World server", "critical,clientAuth", XKU_SSL_CLIENT};
        case Purpose::Keeper: return {"Vision World keeper", "critical,codeSigning", XKU_CODE_SIGN};
    }
    return {};
}

/// Takes one certificate from the front of `der`.
Certificate next_of(std::string_view& der) {
    const auto* next = reinterpret_cast<const unsigned char*>(der.data());
    const auto* const begin = next;
    Certificate certificate{d2i_X509(nullptr, &next, static_cast<long>(der.size())), &X509_free};
    der.remove_prefix(certificate ? static_cast<std::size_t>(next - begin) : der.size());
    return certificate;
}

std::optional<PublicKey> key_in(const X509* certificate) {
    const auto* const key = X509_get0_pubkey(certificate);
    PublicKey::Bytes bytes{};
    auto size = bytes.size();
    if (key == nullptr || EVP_PKEY_get_id(key) != EVP_PKEY_ED25519 ||
        EVP_PKEY_get_raw_public_key(key, bytes.data(), &size) != 1 || size != bytes.size()) {
        return std::nullopt;
    }
    return PublicKey{bytes};
}

bool add_name(X509* certificate, std::string_view text) {
    auto* const name = X509_get_subject_name(certificate);
    return X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC,
                                      reinterpret_cast<const unsigned char*>(text.data()),
                                      static_cast<int>(text.size()), -1, 0) == 1 &&
           X509_set_issuer_name(certificate, name) == 1;
}

bool add_extension(X509* certificate, int kind, const char* value) {
    const Extension extension{X509V3_EXT_conf_nid(nullptr, nullptr, kind, value),
                              &X509_EXTENSION_free};
    return extension && X509_add_ext(certificate, extension.get(), -1) == 1;
}

/// For others it can sign no certificate. What a keeper signs, only our programs take.
bool add_limits(X509* certificate, const char* usage) {
    return add_extension(certificate, NID_basic_constraints, "critical,CA:FALSE") &&
           add_extension(certificate, NID_key_usage, "critical,digitalSignature") &&
           add_extension(certificate, NID_ext_key_usage, usage);
}

bool is_for(X509* certificate, const Wording& wording) {
    std::string name(wording.name.size() + 2, '\0');
    const auto size = X509_NAME_get_text_by_NID(X509_get_subject_name(certificate), NID_commonName,
                                                name.data(), static_cast<int>(name.size()));
    constexpr auto kNeeded = EXFLAG_BCONS | EXFLAG_KUSAGE | EXFLAG_XKUSAGE;
    return size == static_cast<int>(wording.name.size()) && name.starts_with(wording.name) &&
           (X509_get_extension_flags(certificate) & (kNeeded | EXFLAG_CA | EXFLAG_INVALID)) ==
               kNeeded &&
           X509_get_key_usage(certificate) == KU_DIGITAL_SIGNATURE &&
           X509_get_extended_key_usage(certificate) == wording.usage_bit;
}

bool set_time(ASN1_TIME* time, OwnerCertificate::TimePoint value) {
    return ASN1_TIME_set(time, std::chrono::system_clock::to_time_t(value)) != nullptr;
}

}  // namespace

std::string OwnerCertificate::make(const lnsdk::Identity& owner, const PublicKey& key,
                                   Purpose purpose, TimePoint now) {
    const auto wording = wording_of(purpose);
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
        !set_time(X509_getm_notAfter(x509), now + time_for(purpose)) ||
        !add_name(x509, wording.name) || !add_limits(x509, wording.usage) ||
        X509_set_pubkey(x509, subject.get()) != 1 || X509_sign(x509, signer.get(), nullptr) <= 0) {
        return {};
    }
    std::string der(static_cast<std::size_t>(i2d_X509(x509, nullptr)), '\0');
    auto* next = reinterpret_cast<unsigned char*>(der.data());
    static_cast<void>(i2d_X509(x509, &next));
    return der;
}

bool OwnerCertificate::is_good(x509_st* certificate, const PublicKey& owner, Purpose purpose,
                               TimePoint now) {
    const auto& bytes = owner.bytes();
    const Key signer{
        EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, bytes.data(), bytes.size()),
        &EVP_PKEY_free};
    // OpenSSL gives 0 for a time that it cannot read.
    auto time = std::chrono::system_clock::to_time_t(now);
    return signer && X509_verify(certificate, signer.get()) == 1 &&
           is_for(certificate, wording_of(purpose)) &&
           X509_cmp_time(X509_get0_notBefore(certificate), &time) < 0 &&
           X509_cmp_time(X509_get0_notAfter(certificate), &time) > 0;
}

std::optional<PublicKey> OwnerCertificate::holder_of(const std::string& der,
                                                     const PublicKey& owner, Purpose purpose,
                                                     TimePoint now) {
    if (der.size() > kMaxBytes) {
        return std::nullopt;
    }
    std::string_view rest{der};
    const auto certificate = next_of(rest);
    std::optional signer{owner};
    if (!rest.empty()) {
        const auto keeper = next_of(rest);
        const auto is_keeper = keeper && rest.empty() && purpose != Purpose::Keeper &&
                               is_good(keeper.get(), owner, Purpose::Keeper, now);
        signer = is_keeper ? key_in(keeper.get()) : std::nullopt;
    }
    return certificate && signer && is_good(certificate.get(), *signer, purpose, now)
               ? key_in(certificate.get())
               : std::nullopt;
}

}  // namespace vw::nexus
