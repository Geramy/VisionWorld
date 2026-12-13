#pragma once

#include <stdexcept>

namespace vw::files {

/// The bucket does not answer, or not as it should. It can be tried again.
class BucketTrouble : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}  // namespace vw::files
