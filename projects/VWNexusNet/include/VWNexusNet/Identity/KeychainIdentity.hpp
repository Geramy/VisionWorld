#pragma once

#include <LemonadeNexusSDK/Identity.hpp>
#include <LemonadeNexusSDK/IdentityStore.hpp>

#include <filesystem>
#include <memory>

namespace vw::nexus {

/// The identity of this device. It is made once and never leaves the device:
/// `directory` holds it encrypted, under a key in the Keychain.
class KeychainIdentity {
public:
    /// Throws std::runtime_error when the Keychain refuses.
    [[nodiscard]] static lnsdk::Identity load_or_create(
        const std::filesystem::path& directory,
        std::shared_ptr<lnsdk::KeystoreBackend> keychain =
            lnsdk::IdentityStore::platform_backend());
};

}  // namespace vw::nexus
