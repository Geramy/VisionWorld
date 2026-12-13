#pragma once

#include <stdexcept>

namespace vw::client {

/// The door did not open in time. The next try starts from nothing.
class StillClosed : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}  // namespace vw::client
