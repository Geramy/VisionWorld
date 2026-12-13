#pragma once

#include <VWPairing/Crypto/SystemCrypto.hpp>
#include <VWPairing/Keeping/PairKeychain.hpp>

namespace vw::pairing {

[[nodiscard]] const SystemCrypto& system_crypto();

/// The pairs of this device. Those from before the app was installed are gone.
[[nodiscard]] PairKeychain own_store();

}  // namespace vw::pairing
