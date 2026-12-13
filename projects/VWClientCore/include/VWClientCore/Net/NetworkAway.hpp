#pragma once

#include <stdexcept>

namespace vw::client {

/// Nothing at all can be reached from here now. Trying again soon costs nobody anything.
class NetworkAway : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}  // namespace vw::client
