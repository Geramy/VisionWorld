#include <VWNexusNet/Net/RootCertificates.hpp>

#include <LemonadeNexusSDK/LemonadeNexusClient.hpp>

#include <openssl/err.h>
#include <openssl/x509_vfy.h>

#include <memory>
#include <stdexcept>

namespace vw::nexus {

void RootCertificates::trust(const std::filesystem::path& file) {
    const std::unique_ptr<X509_STORE, decltype(&X509_STORE_free)> store{X509_STORE_new(),
                                                                        X509_STORE_free};
    const bool has_some = store && X509_STORE_load_file(store.get(), file.c_str()) == 1;
    ERR_clear_error();
    if (!has_some) {
        throw std::runtime_error("no root certificates in " + file.filename().string());
    }
    lnsdk::set_ca_bundle_path(file);
}

}  // namespace vw::nexus
