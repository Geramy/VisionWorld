#include <VWFiles/Shelf/ShelfList.hpp>

namespace vw::files {

bool ShelfList::add(const FileHash& hash, std::uint64_t size, Time touched) {
    if (files_.contains(hash)) {
        return true;
    }
    if (used_ > room_ || size > room_ - used_) {
        return false;
    }
    files_.emplace(hash, File{size, touched});
    used_ += size;
    return true;
}

void ShelfList::touch(const FileHash& hash) {
    if (const auto found = files_.find(hash); found != files_.end()) {
        found->second.touched = now();
    }
}

void ShelfList::remove(const FileHash& hash) {
    if (const auto found = files_.find(hash); found != files_.end()) {
        used_ -= found->second.size;
        files_.erase(found);
    }
}

std::optional<std::uint64_t> ShelfList::size(const FileHash& hash) const {
    const auto found = files_.find(hash);
    return found != files_.end() ? std::optional{found->second.size} : std::nullopt;
}

std::vector<FileHash> ShelfList::untouched_since(Time time) const {
    std::vector<FileHash> names;
    for (const auto& [name, file] : files_) {
        if (file.touched < time) {
            names.push_back(name);
        }
    }
    return names;
}

}  // namespace vw::files
