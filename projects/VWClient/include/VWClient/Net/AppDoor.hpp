#pragma once

#ifdef VW_WITH_NEXUS
#include <VWClient/Net/NexusDoor.hpp>
#else
#include <VWClient/Net/SocketDoor.hpp>
#endif

namespace vw::client {

/// How this build of the app reaches a server. Its open() returns a connected
/// transport or throws std::runtime_error with the reason.
#ifdef VW_WITH_NEXUS
using AppDoor = NexusDoor;
#else
using AppDoor = SocketDoor;
#endif

}  // namespace vw::client
