#pragma once

#include <VWPublicWorld/Person/TestPerson.hpp>

namespace vw::publicworld {

/// Keeps who this headset is in the public test world, and nowhere else.
class TestPersonKeychain {
public:
    /// Throws std::runtime_error when the Keychain refuses.
    [[nodiscard]] static TestPerson load_or_create();
};

}  // namespace vw::publicworld
