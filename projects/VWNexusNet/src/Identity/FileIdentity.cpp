#include <VWNexusNet/Identity/FileIdentity.hpp>

#include <stdexcept>

namespace vw::nexus {
namespace {

bool is_private(const std::filesystem::path& file) {
    using std::filesystem::perms;
    const auto others = perms::group_all | perms::others_all;
    return (std::filesystem::status(file).permissions() & others) == perms::none;
}

}  // namespace

lnsdk::Identity FileIdentity::load_or_create(const std::filesystem::path& file) {
    lnsdk::Identity identity;
    if (std::filesystem::exists(file)) {
        if (!is_private(file)) {
            throw std::runtime_error("others can read the identity in " + file.string() +
                                     "; give it mode 0600");
        }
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
