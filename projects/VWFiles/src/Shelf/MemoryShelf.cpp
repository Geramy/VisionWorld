#include <VWFiles/Shelf/MemoryShelf.hpp>

namespace vw::files {

Keeping MemoryShelf::do_keep(const FileHash& hash, ByteView content) {
    const std::scoped_lock lock{mutex_};
    if (!list_.add(hash, content.size())) {
        return Keeping::Full;
    }
    files_.try_emplace(hash, content.begin(), content.end());
    locked_.erase(hash);
    return Keeping::Kept;
}

std::optional<ByteBuffer> MemoryShelf::do_read(const FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    const auto found = files_.find(hash);
    return found != files_.end() ? std::optional{found->second} : std::nullopt;
}

std::optional<std::uint64_t> MemoryShelf::do_size(const FileHash& hash) const {
    const std::scoped_lock lock{mutex_};
    return list_.size(hash);
}

void MemoryShelf::do_remove(const FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    list_.remove(hash);
    files_.erase(hash);
    locked_.erase(hash);
}

void MemoryShelf::do_lock_away(const FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    if (auto file = files_.extract(hash)) {
        locked_[hash] = {std::move(file.mapped()), ShelfList::now()};
        list_.remove(hash);
    }
}

void MemoryShelf::do_clear_locked(ShelfList::Time before) {
    const std::scoped_lock lock{mutex_};
    std::erase_if(locked_, [&](const auto& one) { return one.second.since < before; });
}

std::uint64_t MemoryShelf::do_used() const {
    const std::scoped_lock lock{mutex_};
    return list_.used();
}

void MemoryShelf::do_touch(const FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    list_.touch(hash);
}

std::vector<FileHash> MemoryShelf::do_untouched_since(ShelfList::Time time) const {
    const std::scoped_lock lock{mutex_};
    return list_.untouched_since(time);
}

}  // namespace vw::files
