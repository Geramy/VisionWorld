#include <VWClientCore/Files/KeptFiles.hpp>

#include <utility>

namespace vw::client {

KeptFiles::KeptFiles(std::shared_ptr<FileLink> link, const std::filesystem::path& folder,
                     std::uint64_t free_for_others, std::uint64_t room)
    : link_(std::move(link)), shelf_(folder, room, free_for_others) {}

void KeptFiles::tend(TimePoint now) {
    std::erase_if(asked_for_, [&](const files::FileHash& hash) {
        const auto file = link_->take_fetched(hash);
        if (file && file->content) {
            keep(*file);
        } else if (file) {
            missing_since_[hash] = now;
        }
        return file.has_value();
    });
}

void KeptFiles::keep(const FileLink::Fetched& file) {
    using namespace std::chrono_literals;
    // Those that nobody needed for longest go first.
    for (const std::chrono::seconds age : {7 * 24h, 24h, 1h, 1h / 60}) {
        if (shelf_.keep(*file.content) != files::Keeping::Full) {
            break;
        }
        for (const auto& hash : shelf_.untouched_since(files::ShelfList::now() - age)) {
            shelf_.remove(hash);
        }
    }
    if (shelf_.keep(*file.content) != files::Keeping::Kept) {
        in_hand_[file.hash] = file.content;
    }
}

FileLink::Content KeptFiles::find(const FileLink::Fetching& file, TimePoint now) {
    if (const auto held = in_hand_.extract(file.hash)) {
        return held.mapped();
    }
    if (auto content = shelf_.read(file.hash)) {
        shelf_.touch(file.hash);
        return std::make_shared<const ByteBuffer>(*std::move(content));
    }
    // The system may have taken the file away.
    shelf_.remove(file.hash);
    if (const auto missing = missing_since_.find(file.hash); missing != missing_since_.end()) {
        if (now - missing->second < kBeforeNextTry) {
            return nullptr;
        }
        missing_since_.erase(missing);
    }
    asked_for_.insert(file.hash);
    link_->fetch(file);
    return nullptr;
}

}  // namespace vw::client
