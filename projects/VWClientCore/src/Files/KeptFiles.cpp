#include <VWClientCore/Files/KeptFiles.hpp>

#include <VWFiles/Shelf/ShelfSpace.hpp>

#include <utility>

namespace vw::client {

KeptFiles::KeptFiles(std::shared_ptr<FileLink> link, const std::filesystem::path& folder,
                     std::uint64_t free_for_others, std::uint64_t room)
    : link_(std::move(link)), shelf_(folder, room, free_for_others) {}

void KeptFiles::tend(TimePoint now) {
    while (const auto file = link_->take_fetched()) {
        if (file->content) {
            keep(*file);
        } else {
            ask_again_[file->hash] = now + (file->is_sought ? kWhileSought : kBeforeNextTry);
        }
    }
    while (const auto asked = link_->take_asked()) {
        if (auto content = shelf_.read(*asked)) {
            link_->help(*asked, std::make_shared<const ByteBuffer>(*std::move(content)));
        }
    }
}

void KeptFiles::keep(const FileLink::Fetched& file) {
    const auto keeping = files::ShelfSpace::keep(shelf_, *file.content, [](const auto&) { return true; });
    if (keeping != files::Keeping::Kept) {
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
    if (const auto missing = ask_again_.find(file.hash); missing != ask_again_.end()) {
        if (now < missing->second) {
            return nullptr;
        }
        ask_again_.erase(missing);
    }
    link_->fetch(file);
    return nullptr;
}

}  // namespace vw::client
