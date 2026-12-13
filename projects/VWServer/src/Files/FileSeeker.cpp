#include <VWServer/Files/FileSeeker.hpp>

namespace vw::server {

void FileSeeker::seek(const files::FileHash& hash, files::FileKind kind, TimePoint now) {
    searches_.try_emplace(hash, Search{.kind = kind, .next_at = now});
}

std::optional<files::FileKind> FileSeeker::sought(const files::FileHash& hash) const {
    const auto found = searches_.find(hash);
    return found != searches_.end() && !found->second.is_over ? std::optional{found->second.kind}
                                                              : std::nullopt;
}

void FileSeeker::has(const files::FileHash& hash, PeerId peer) {
    auto& holders = holders_[hash];
    if (std::ranges::find(holders, peer) == holders.end()) {
        holders.push_back(peer);
        if (holders.size() > kHoldersOfOne) {
            holders.pop_front();
        }
    }
}

void FileSeeker::is_coming(const files::FileHash& hash, TimePoint now) {
    if (const auto found = searches_.find(hash); found != searches_.end()) {
        found->second.next_at = now + kSilence;
    }
}

}  // namespace vw::server
