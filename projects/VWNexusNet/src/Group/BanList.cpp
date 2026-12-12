#include <VWNexusNet/Group/BanList.hpp>

#include <fstream>
#include <sstream>

namespace vw::nexus {

BanList BanList::read(const std::filesystem::path& file) {
    BanList list;
    std::ifstream lines{file};
    for (std::string line; std::getline(lines, line);) {
        std::string fingerprint;
        if (std::istringstream{line} >> fingerprint && !fingerprint.starts_with('#')) {
            list.fingerprints_.insert(fingerprint);
        }
    }
    return list;
}

}  // namespace vw::nexus
