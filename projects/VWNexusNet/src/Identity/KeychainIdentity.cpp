#include <VWNexusNet/Identity/KeychainIdentity.hpp>

#include <stdexcept>
#include <utility>

namespace vw::nexus {

lnsdk::Identity KeychainIdentity::load_or_create(const std::filesystem::path& directory,
                                                 std::shared_ptr<lnsdk::KeystoreBackend> keychain) {
    lnsdk::IdentityStore store{directory, std::move(keychain)};
    lnsdk::Identity identity;
    auto result = store.load(identity);
    if (result == lnsdk::StoreResult::Invalid) {
        // The Keychain no longer has the key, as after moving to a new device.
        static_cast<void>(store.remove());
        result = lnsdk::StoreResult::NotFound;
    }
    if (result == lnsdk::StoreResult::NotFound) {
        result = store.create(identity);
    }
    if (result != lnsdk::StoreResult::Ok) {
        throw std::runtime_error("the Keychain does not give the key of this device");
    }
    return identity;
}

}  // namespace vw::nexus
