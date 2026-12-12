#pragma once

#include <VWClient/Net/SocketDoor.hpp>

namespace vw::client {

/// How this build of the app reaches a server. Its open() returns a connected
/// transport or throws std::runtime_error with the reason.
using AppDoor = SocketDoor;

}  // namespace vw::client
