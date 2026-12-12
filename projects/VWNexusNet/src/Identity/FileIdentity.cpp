#include <VWNexusNet/Identity/FileIdentity.hpp>

#include <stdexcept>

namespace vw::nexus {

lnsdk::Identity FileIdentity::load_or_create(const std::filesystem::path& file) {
    lnsdk::Identity identity;
    if (std::filesystem::exists(file)) {
        // A new identity would lock out every app that knows the old one.
        if (!identity.load(file)) {
            throw std::runtime_error("cannot read the identity in " + file.string());
        }
        return identity;
    }
    identity.generate();
    if (!identity.save(file)) {
        throw std::runtime_error("cannot write the identity to " + file.string());
    }
    return identity;
}

}  // namespace vw::nexus
