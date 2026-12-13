#pragma once

#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace vw::nexus {

/// A store for PersonKeyring: items that iCloud Keychain brings to every headset of the
/// same Apple Account, and that stay when the app is deleted. While iCloud Keychain is
/// off they stay on this headset. All throw std::runtime_error when it is refused.
class SharedKeychain {
public:
    [[nodiscard]] std::map<std::string, std::vector<std::uint8_t>> read_all();
    void add(const std::string& name, std::span<const std::uint8_t> bytes);
    /// Also from the other headsets.
    void remove_all();
};

}  // namespace vw::nexus
