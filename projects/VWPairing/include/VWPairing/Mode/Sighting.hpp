#pragma once

namespace vw::pairing {

/// Whose glasses are running Vision World on this network.
enum class Glasses { None, Unpaired, Own };

/// Whether the person lets the app look for devices on their network.
enum class NetworkPermission { Unknown, Granted, Refused };

}  // namespace vw::pairing
