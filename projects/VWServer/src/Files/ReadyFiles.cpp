#include <VWServer/Files/ReadyFiles.hpp>

#include <algorithm>
#include <utility>

namespace vw::server {

FileContent ReadyFiles::find(const files::FileHash& hash) {
    const auto found = std::ranges::find(files_, hash, &Ready::hash);
    if (found == files_.end()) {
        return nullptr;
    }
    files_.splice(files_.begin(), files_, found);
    return files_.front().content;
}

void ReadyFiles::add(const files::FileHash& hash, FileContent content) {
    used_ += content->size();
    files_.push_front({hash, std::move(content)});
    while (used_ > room_ && files_.size() > 1) {
        used_ -= files_.back().content->size();
        files_.pop_back();
    }
}

void ReadyFiles::remove(const files::FileHash& hash) {
    const auto found = std::ranges::find(files_, hash, &Ready::hash);
    if (found != files_.end()) {
        used_ -= found->content->size();
        files_.erase(found);
    }
}

}  // namespace vw::server
