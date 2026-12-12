#pragma once

#include <stdexcept>

namespace vw::client {

/// The server is there, and asks to come back in a moment.
class WorldBusy : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}  // namespace vw::client
