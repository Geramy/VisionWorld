#pragma once

#include <VWFiles/Bucket/BucketBooks.hpp>
#include <VWFiles/Bucket/BucketErrands.hpp>
#include <VWFiles/Bucket/BucketHealth.hpp>
#include <VWFiles/Shelf/DiskShelf.hpp>
#include <VWFiles/Shelf/ShelfSpace.hpp>

#include <algorithm>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

namespace vw::files {

/// Files in a bucket, and on a disk those that came or were needed lately. A new file is kept as
/// soon as it lies on the disk, and goes to the bucket in the background. While the bucket is
/// away everything on the disk can be had, and new files wait there.
template <typename Bucket>
class BucketShelf : public IFileShelf<BucketShelf<Bucket>> {
public:
    BucketShelf(std::shared_ptr<Bucket> bucket, std::unique_ptr<DiskShelf> disk,
                BucketHealth::Report report)
        : bucket_(std::move(bucket)),
          disk_(std::move(disk)),
          errands_(*bucket_, *disk_),
          health_(std::move(report)) {
        for (const auto& hash : disk_->untouched_since(ShelfList::Time::max())) {
            books_.found_here(hash, disk_->size(hash).value_or(0));
        }
        thread_ = std::thread{[this] { work(); }};
    }

    /// What is not in the bucket yet stays on the disk for the next start.
    ~BucketShelf() {
        {
            const std::scoped_lock lock{mutex_};
            is_stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }
    BucketShelf(const BucketShelf&) = delete;
    BucketShelf& operator=(const BucketShelf&) = delete;

    struct State {
        std::size_t files = 0;
        std::uint64_t bytes = 0;
        /// Files that the bucket does not have yet as they should be.
        std::size_t open = 0;
        bool is_away = false;
    };
    [[nodiscard]] State state() const {
        const std::scoped_lock lock{mutex_};
        return {books_.count(), books_.used(), books_.open(), health_.is_away()};
    }

private:
    friend class IFileShelf<BucketShelf<Bucket>>;
    using Wish = BucketBooks::Wish;

    [[nodiscard]] Keeping do_keep(const FileHash& hash, ByteView content) {
        // Also what is in the bucket: it may be away, or about to lose what was locked.
        const auto keeping = keep_on_disk(content);
        if (keeping == Keeping::Kept) {
            want(hash, content.size(), Wish::Keep);
        }
        return keeping;
    }

    [[nodiscard]] std::optional<ByteBuffer> do_read(const FileHash& hash) {
        {
            const std::scoped_lock lock{mutex_};
            if (books_.is_locked(hash)) {
                return std::nullopt;
            }
        }
        if (auto content = disk_->read(hash)) {
            disk_->touch(hash);
            return content;
        }
        // What the disk has spoiled comes from the bucket again.
        disk_->remove(hash);
        std::optional<ByteBuffer> content;
        if (health_.is_away()) {
            return content;
        }
        if (!health_.attempt([&] { content = errands_.fetch(hash); })) {
            // The thread asks until the bucket is back.
            const std::scoped_lock lock{mutex_};
            changed_.notify_all();
        } else if (content) {
            static_cast<void>(keep_on_disk(*content));
        } else {
            const std::scoped_lock lock{mutex_};
            books_.missed(hash);
        }
        return content;
    }

    [[nodiscard]] std::optional<std::uint64_t> do_size(const FileHash& hash) const {
        const std::scoped_lock lock{mutex_};
        return books_.size(hash);
    }

    void do_remove(const FileHash& hash) {
        disk_->remove(hash);
        want(hash, 0, Wish::Erase);
    }
    void do_lock_away(const FileHash& hash) {
        const std::scoped_lock lock{mutex_};
        const auto size = books_.size(hash);
        if (size || !is_known_) {
            books_.want(hash, size.value_or(0), Wish::Lock, ShelfList::now());
            if (books_.is_there(hash)) {
                disk_->remove(hash);
            }
            changed_.notify_all();
        }
    }
    void do_clear_locked(ShelfList::Time before) {
        const std::scoped_lock lock{mutex_};
        for (const auto& hash : books_.locked_before(before)) {
            disk_->remove(hash);
            books_.want(hash, 0, Wish::Erase, ShelfList::now());
        }
        changed_.notify_all();
    }

    [[nodiscard]] std::uint64_t do_used() const {
        const std::scoped_lock lock{mutex_};
        return books_.used();
    }
    void do_touch(const FileHash& hash) {
        const std::scoped_lock lock{mutex_};
        books_.touch(hash, ShelfList::now());
    }
    [[nodiscard]] std::vector<FileHash> do_untouched_since(ShelfList::Time time) const {
        const std::scoped_lock lock{mutex_};
        return books_.untouched_since(time);
    }

    void want(const FileHash& hash, std::uint64_t size, Wish wish) {
        const std::scoped_lock lock{mutex_};
        books_.want(hash, size, wish, ShelfList::now());
        changed_.notify_all();
    }

    /// Only what the bucket has leaves the disk.
    [[nodiscard]] Keeping keep_on_disk(ByteView content) {
        return ShelfSpace::keep(*disk_, content, [this](const auto& hash) {
            const std::scoped_lock lock{mutex_};
            return books_.is_there(hash);
        });
    }

    void work() {
        std::unique_lock lock{mutex_};
        auto pause = kFirstPause;
        while (!is_stopping_) {
            const auto task = is_known_ ? books_.next() : std::nullopt;
            if (is_known_ && !task && !health_.is_away()) {
                changed_.wait(lock);
                continue;
            }
            lock.unlock();
            const bool went_well = !is_known_ ? look() : task ? run(*task) : asks();
            lock.lock();
            if (went_well) {
                pause = kFirstPause;
            } else {
                changed_.wait_for(lock, pause, [&] { return is_stopping_; });
                pause = std::min(2 * pause, kLongestPause);
            }
        }
    }

    [[nodiscard]] bool run(const BucketBooks::Task& task) {
        return health_.attempt([&] {
            const bool is_done = errands_.run(task);
            const std::scoped_lock lock{mutex_};
            if (!is_done) {
                books_.lost(task.hash);
                return;
            }
            books_.done(task);
            if (task.step == BucketBooks::Step::SetMark) {
                disk_->remove(task.hash);
            }
        });
    }

    /// Whether the bucket is back.
    [[nodiscard]] bool asks() {
        return health_.attempt([&] { static_cast<void>(errands_.fetch({})); });
    }

    [[nodiscard]] bool look() {
        return health_.attempt([&] {
            const auto found = errands_.look();
            const std::scoped_lock lock{mutex_};
            for (const auto& entry : found.files) {
                if (const auto hash = BucketNames::read(entry.name)) {
                    books_.found_there(*hash, entry.size, entry.changed_at);
                }
            }
            for (const auto& entry : found.marks) {
                if (const auto hash = BucketNames::read(entry.name)) {
                    books_.found_mark(*hash, entry.changed_at);
                }
            }
            is_known_ = true;
        });
    }

    static constexpr std::chrono::milliseconds kFirstPause{1'000};
    static constexpr std::chrono::milliseconds kLongestPause{30'000};

    std::shared_ptr<Bucket> bucket_;
    std::unique_ptr<DiskShelf> disk_;
    BucketErrands<Bucket> errands_;
    BucketHealth health_;

    mutable std::mutex mutex_;
    std::condition_variable changed_;
    BucketBooks books_;
    /// The bucket has said what it holds. Only the thread changes it.
    bool is_known_ = false;
    bool is_stopping_ = false;
    std::thread thread_;
};

}  // namespace vw::files
