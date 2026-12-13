#pragma once

#include <VWFiles/Shelf/IFileShelf.hpp>
#include <VWFiles/Shelf/ShelfList.hpp>

#include <map>
#include <mutex>

namespace vw::files {

/// Forgets everything when the server stops. For tests and for a world without a disk.
class MemoryShelf : public IFileShelf<MemoryShelf> {
public:
    static constexpr std::uint64_t kUsualRoom = std::uint64_t{256} << 20U;

    explicit MemoryShelf(std::uint64_t room = kUsualRoom) : list_(room) {}

private:
    friend class IFileShelf<MemoryShelf>;

    [[nodiscard]] Keeping do_keep(const FileHash& hash, ByteView content);
    [[nodiscard]] std::optional<ByteBuffer> do_read(const FileHash& hash);
    [[nodiscard]] std::optional<std::uint64_t> do_size(const FileHash& hash) const;
    void do_remove(const FileHash& hash);
    void do_lock_away(const FileHash& hash);
    void do_clear_locked(ShelfList::Time before);
    [[nodiscard]] std::uint64_t do_used() const;
    void do_touch(const FileHash& hash);
    [[nodiscard]] std::vector<FileHash> do_untouched_since(ShelfList::Time time) const;

    mutable std::mutex mutex_;
    ShelfList list_;
    std::map<FileHash, ByteBuffer> files_;
    struct Locked {
        ByteBuffer content;
        ShelfList::Time since;
    };
    std::map<FileHash, Locked> locked_;
};

}  // namespace vw::files
