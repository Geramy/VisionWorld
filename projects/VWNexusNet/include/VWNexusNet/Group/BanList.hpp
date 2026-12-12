#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <filesystem>
#include <set>
#include <string>

namespace vw::nexus {

/// Who may not play: a file with one key fingerprint on each line, as the
/// server's log shows them. Anything after the fingerprint is a note.
class BanList {
public:
    /// No file means that nobody is banned. Throws std::runtime_error when there is
    /// one that cannot be read.
    [[nodiscard]] static BanList read(const std::filesystem::path& file);

    [[nodiscard]] bool is_empty() const { return fingerprints_.empty(); }
    [[nodiscard]] bool has(const PublicKey& device) const {
        return fingerprints_.contains(device.fingerprint());
    }

private:
    std::set<std::string> fingerprints_;
};

}  // namespace vw::nexus
