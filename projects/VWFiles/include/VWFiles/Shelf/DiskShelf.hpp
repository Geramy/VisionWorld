#pragma once

#include <VWFiles/Shelf/IFileShelf.hpp>
#include <VWFiles/Shelf/ShelfList.hpp>

#include <filesystem>
#include <mutex>

namespace vw::files {

/// Files in a folder of the server that belongs to nothing else.
class DiskShelf : public IFileShelf<DiskShelf> {
public:
    /// Looks at what is there, and removes what a server left half written. Throws when the
    /// folder cannot be used. Nothing more is kept once fewer than `free_for_others` bytes of the
    /// disk would be left.
    DiskShelf(std::filesystem::path folder, std::uint64_t room, std::uint64_t free_for_others = 0);

private:
    friend class IFileShelf<DiskShelf>;

    [[nodiscard]] Keeping do_keep(const FileHash& hash, ByteView content);
    [[nodiscard]] std::optional<ByteBuffer> do_read(const FileHash& hash);
    [[nodiscard]] std::optional<std::uint64_t> do_size(const FileHash& hash) const;
    void do_remove(const FileHash& hash);
    void do_lock_away(const FileHash& hash);
    void do_clear_locked(ShelfList::Time before);
    [[nodiscard]] std::uint64_t do_used() const;
    void do_touch(const FileHash& hash);
    [[nodiscard]] std::vector<FileHash> do_untouched_since(ShelfList::Time time) const;

    /// No folder gets too long: the first two letters are a folder of their own.
    [[nodiscard]] std::filesystem::path path_of(const FileHash& hash) const;
    [[nodiscard]] std::filesystem::path locked_path_of(const FileHash& hash) const;
    [[nodiscard]] bool has_space_for(std::uint64_t bytes) const;

    std::filesystem::path folder_;
    std::uint64_t free_for_others_;
    mutable std::mutex mutex_;
    ShelfList list_;
};

}  // namespace vw::files
