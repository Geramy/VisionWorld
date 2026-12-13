#pragma once

#include <stdexcept>

namespace vw::client {

/// The network is there, but no server of the world answers.
class WorldClosed : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}  // namespace vw::client
