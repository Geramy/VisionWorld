#pragma once

#include <VWPublicWorld/Person/TestPerson.hpp>

namespace vw::publicworld {

/// Keeps who this headset is in the public test world, and nowhere else.
class TestPersonKeychain {
public:
    /// Both throw std::runtime_error when the Keychain refuses.
    [[nodiscard]] static TestPerson load_or_create();
    static void forget();
};

}  // namespace vw::publicworld
