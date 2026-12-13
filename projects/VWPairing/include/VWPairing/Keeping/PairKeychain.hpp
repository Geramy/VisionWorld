#pragma once

#include <VWPairing/Keeping/IPairStore.hpp>

namespace vw::pairing {

/// The pairs of this device, in its keychain. They open only while it is unlocked, are in no
/// backup and go to no other device.
class PairKeychain : public IPairStore<PairKeychain> {
public:
    PairKeychain() = default;

    /// For the first start after the app was installed, as the keychain outlives the app.
    static void remove_all();

private:
    friend IPairStore<PairKeychain>;

    /// None also while the device is locked.
    [[nodiscard]] static std::vector<Pair> do_all();
    [[nodiscard]] static bool do_keep(const Pair& pair);
    static void do_remove(const Bytes32& name);
};

}  // namespace vw::pairing
