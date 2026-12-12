#include <VWNexusNet/Group/BanList.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace vw::nexus {

BanList BanList::read(const std::filesystem::path& file) {
    BanList list;
    if (!std::filesystem::exists(file)) {
        return list;
    }
    std::ifstream lines{file};
    if (!std::filesystem::is_regular_file(file) || !lines.is_open()) {
        throw std::runtime_error("cannot read the bans in " + file.string());
    }
    for (std::string line; std::getline(lines, line);) {
        std::string fingerprint;
        if (std::istringstream{line} >> fingerprint && !fingerprint.starts_with('#')) {
            list.fingerprints_.insert(fingerprint);
        }
    }
    return list;
}

}  // namespace vw::nexus
