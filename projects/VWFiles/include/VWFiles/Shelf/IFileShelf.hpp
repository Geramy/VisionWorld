#pragma once

#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::files {

enum class Keeping : std::uint8_t {
    Kept,
    /// The shelf has no room left.
    Full,
    /// The disk did not take it. It can be tried again.
    Failed,
};

/// CRTP base of what keeps large files, each once, under the hash of its content. Derived
/// provides:
///   Keeping do_keep(const FileHash& hash, ByteView content);
///   std::optional<ByteBuffer> do_read(const FileHash& hash);
///   std::optional<std::uint64_t> do_size(const FileHash& hash) const;
///   void do_remove(const FileHash& hash);
///   void do_lock_away(const FileHash& hash);
///   void do_clear_locked(std::chrono::sys_seconds before);
///   std::uint64_t do_used() const;
///   void do_touch(const FileHash& hash);
///   std::vector<FileHash> do_untouched_since(std::chrono::sys_seconds time) const;
/// Keeping, reading and removing may take long, so they do not belong on the thread of the world.
template <typename Derived>
class IFileShelf {
public:
    /// A file that is there already is kept once.
    [[nodiscard]] Keeping keep(ByteView content) {
        return self().do_keep(Sha256::of(content), content);
    }

    /// Empty when it is not there, or is no longer what its name says.
    [[nodiscard]] std::optional<ByteBuffer> read(const FileHash& hash) {
        auto content = self().do_read(hash);
        if (content && Sha256::of(*content) != hash) {
            // So that it can be kept again.
            self().do_remove(hash);
            content.reset();
        }
        return content;
    }

    /// In bytes. Empty when it is not there.
    [[nodiscard]] std::optional<std::uint64_t> size(const FileHash& hash) const {
        return self().do_size(hash);
    }

    /// For good.
    void remove(const FileHash& hash) { self().do_remove(hash); }

    /// Nobody gets it any more, but it is there until `clear_locked`. Whoever keeps the same
    /// file again brings it back.
    void lock_away(const FileHash& hash) { self().do_lock_away(hash); }
    /// Removes for good what was locked away before this time.
    void clear_locked(std::chrono::sys_seconds before) { self().do_clear_locked(before); }

    /// Says that somebody needs it now.
    void touch(const FileHash& hash) { self().do_touch(hash); }
    /// Those that were neither brought nor touched since then.
    [[nodiscard]] std::vector<FileHash> untouched_since(std::chrono::sys_seconds time) const {
        return self().do_untouched_since(time);
    }
    /// By all files together, in bytes.
    [[nodiscard]] std::uint64_t used() const { return self().do_used(); }

protected:
    IFileShelf() = default;
    ~IFileShelf() = default;
    IFileShelf(const IFileShelf&) = default;
    IFileShelf& operator=(const IFileShelf&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::files
