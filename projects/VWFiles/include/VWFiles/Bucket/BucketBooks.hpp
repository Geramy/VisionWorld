#pragma once

#include <VWFiles/Shelf/ShelfList.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace vw::files {

/// What should be in a bucket, what is there, and so what is still to be done. Not for several
/// threads at once.
class BucketBooks {
public:
    using Time = ShelfList::Time;

    enum class Wish : std::uint8_t {
        Keep,
        /// Nobody gets it. It is there in case somebody wants it back.
        Lock,
        Erase,
    };
    /// What brings the bucket one step closer to what is wished.
    enum class Step : std::uint8_t {
        Upload,
        SetMark,
        TakeMark,
        Erase,
    };
    struct Task {
        FileHash hash;
        Step step;
    };

    /// `wish` counts from now on, also over what the bucket says later.
    void want(const FileHash& hash, std::uint64_t size, Wish wish, Time now);
    /// Was on the disk when the server started. What the bucket says about it counts.
    void found_here(const FileHash& hash, std::uint64_t size);
    void found_there(const FileHash& hash, std::uint64_t size, Time changed_at);
    /// The bucket says that it was locked away then.
    void found_mark(const FileHash& hash, Time locked_at);
    void touch(const FileHash& hash, Time now);

    /// Nothing when all is done. Each file has its turn, so one that fails keeps no other waiting.
    [[nodiscard]] std::optional<Task> next();
    /// It is in the bucket now, whatever was wished meanwhile.
    void done(const Task& task);
    /// It was to be uploaded, and the disk does not have it any more.
    void lost(const FileHash& hash);
    /// The bucket should have it, and does not.
    void missed(const FileHash& hash);

    /// Of one that people may have.
    [[nodiscard]] std::optional<std::uint64_t> size(const FileHash& hash) const;
    [[nodiscard]] bool is_locked(const FileHash& hash) const;
    [[nodiscard]] bool is_there(const FileHash& hash) const;
    [[nodiscard]] std::vector<FileHash> untouched_since(Time time) const;
    [[nodiscard]] std::vector<FileHash> locked_before(Time time) const;

    /// Of all files that are not to be erased, in bytes.
    [[nodiscard]] std::uint64_t used() const { return used_; }
    [[nodiscard]] std::size_t count() const { return files_.size(); }
    /// How many files are not yet as they should be.
    [[nodiscard]] std::size_t open() const { return open_.size(); }

private:
    struct File {
        std::uint64_t size = 0;
        Time touched{};
        Time locked_at{};
        Wish wish = Wish::Keep;
        bool is_there = false;
        bool has_mark = false;
        /// Somebody said so since the server started.
        bool is_decided = false;
    };

    [[nodiscard]] static std::optional<Step> step_for(const File& file);
    /// `size` may be 0 while it is not known.
    File& file(const FileHash& hash, std::uint64_t size);
    void look_at(const FileHash& hash);

    std::map<FileHash, File> files_;
    std::set<FileHash> open_;
    /// Whose turn was last.
    FileHash last_{};
    std::uint64_t used_ = 0;
};

}  // namespace vw::files
