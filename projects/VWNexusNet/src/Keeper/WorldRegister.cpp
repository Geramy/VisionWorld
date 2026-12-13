#include <VWNexusNet/Keeper/WorldRegister.hpp>

#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace vw::nexus {

WorldRegister::WorldRegister(std::filesystem::path file, std::size_t most)
    : file_(std::move(file)), most_(most) {
    if (!std::filesystem::exists(file_)) {
        return;
    }
    std::ifstream lines{file_};
    for (std::string line; std::getline(lines, line);) {
        if (const auto device = PublicKey::parse(line)) {
            devices_.insert(*device);
        }
    }
    if (!lines.eof()) {
        throw std::runtime_error("cannot read the world servers in " + file_.string());
    }
}

bool WorldRegister::has(const PublicKey& device) const {
    const std::scoped_lock lock{mutex_};
    return devices_.contains(device);
}

std::set<PublicKey> WorldRegister::devices() const {
    const std::scoped_lock lock{mutex_};
    return devices_;
}

bool WorldRegister::is_full() const {
    const std::scoped_lock lock{mutex_};
    return devices_.size() >= most_;
}

bool WorldRegister::enter(const PublicKey& device) {
    const std::scoped_lock lock{mutex_};
    if (devices_.contains(device)) {
        return true;
    }
    if (devices_.size() >= most_) {
        return false;
    }
    devices_.insert(device);
    write();
    return true;
}

void WorldRegister::strike(const BanList& banned) {
    const std::scoped_lock lock{mutex_};
    if (std::erase_if(devices_, [&](const auto& device) { return banned.has(device); }) > 0) {
        write();
    }
}

void WorldRegister::write() const {
    using std::filesystem::perms;
    auto next = file_;
    next += ".new";
    std::ofstream output{next};
    std::error_code error;
    std::filesystem::permissions(next, perms::owner_read | perms::owner_write, error);
    for (const auto& device : devices_) {
        output << device.text() << '\n';
    }
    output.close();
    if (output && !error) {
        std::filesystem::rename(next, file_, error);
    }
    if (!output || error) {
        throw std::runtime_error("cannot write " + file_.string());
    }
}

}  // namespace vw::nexus
