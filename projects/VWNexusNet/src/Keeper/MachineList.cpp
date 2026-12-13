#include <VWNexusNet/Keeper/MachineList.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace vw::nexus {

MachineList MachineList::read(const std::filesystem::path& file) {
    MachineList list;
    if (!std::filesystem::exists(file)) {
        return list;
    }
    std::ifstream lines{file};
    if (!std::filesystem::is_regular_file(file) || !lines.is_open()) {
        throw std::runtime_error("cannot read the machines in " + file.string());
    }
    for (std::string line; std::getline(lines, line);) {
        std::string text;
        if (!(std::istringstream{line} >> text) || text.starts_with('#')) {
            continue;
        }
        const auto key = PublicKey::parse(text);
        if (!key) {
            throw std::runtime_error("no public key: \"" + text + "\" in " + file.string());
        }
        list.keys_.insert(*key);
    }
    return list;
}

}  // namespace vw::nexus
