#pragma once

#import <VWPairing/App/PairedDevice.h>
#include <VWPairing/Exchange/ExchangeEnd.hpp>
#include <VWPairing/Keeping/Pair.hpp>

namespace vw::pairing {

[[nodiscard]] VWPairedDevice* make_paired_device(const Pair& pair, bool is_connected);
[[nodiscard]] Bytes32 name_of(VWPairedDevice* device);
[[nodiscard]] VWPairingEnd end_for_app(ExchangeEnd end);

}  // namespace vw::pairing
