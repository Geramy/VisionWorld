#pragma once

#include <VWFiles/Shelf/IFileShelf.hpp>
#include <VWServer/Files/FileCheck.hpp>
#include <VWServer/Files/FileErrands.hpp>

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace vw::server {

/// Checks, stores and reads files on a thread of its own, one after the other.
template <typename Shelf>
class FileThread {
public:
    explicit FileThread(std::shared_ptr<Shelf> shelf)
        : shelf_(std::move(shelf)), thread_([this] { work(); }) {}

    /// What still waits is not done: whoever sent it is told nothing and offers it again.
    ~FileThread() {
        {
            const std::scoped_lock lock{mutex_};
            is_stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }

    FileThread(const FileThread&) = delete;
    FileThread& operator=(const FileThread&) = delete;

    void add(FileErrand errand) {
        {
            const std::scoped_lock lock{mutex_};
            waiting_.push_back(std::move(errand));
        }
        changed_.notify_all();
    }

    [[nodiscard]] std::vector<FileNews> take_news() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(news_, {});
    }

private:
    /// Nothing that people brought is gone for good before this time.
    static constexpr std::chrono::hours kLockedFor{30 * 24};

    void work() {
        std::unique_lock lock{mutex_};
        while (true) {
            changed_.wait(lock, [&] { return is_stopping_ || !waiting_.empty(); });
            if (is_stopping_) {
                return;
            }
            auto errand = std::move(waiting_.front());
            waiting_.pop_front();
            lock.unlock();
            auto news = std::visit([&](auto& one) -> FileNews { return run(one); }, errand);
            lock.lock();
            news_.push_back(std::move(news));
        }
    }

    [[nodiscard]] FileSettled run(KeepFile& errand) {
        using files::FileState;
        FileSettled settled{.hash = errand.file.hash(), .size = errand.file.size(), .state = FileState::Wrong};
        const auto content = std::move(errand.file).take();
        if (!content) {
            return settled;
        }
        if (errand.kind == files::FileKind::Model) {
            settled.model = FileCheck::model_in(*content);
            settled.state = errand.is_sought && settled.model ? FileState::Kept : state_of(settled.model);
        } else if (FileCheck::is_page(*content)) {
            settled.state = FileState::Kept;
        }
        if (settled.state == FileState::Kept) {
            const auto keeping = shelf_->keep(*content);
            settled.state = keeping == files::Keeping::Kept   ? FileState::Kept
                            : keeping == files::Keeping::Full ? FileState::Full
                                                              : FileState::Busy;
        }
        return settled;
    }
    [[nodiscard]] FileSettled run(const CheckModel& errand) {
        const auto content = shelf_->read(errand.hash);
        FileSettled settled{.hash = errand.hash,
                            .model = content ? FileCheck::model_in(*content) : std::nullopt};
        settled.state = content ? state_of(settled.model) : files::FileState::Busy;
        return settled;
    }
    /// A model is nothing without its pictures.
    [[nodiscard]] files::FileState state_of(const std::optional<things::ModelFacts>& model) {
        if (!model) {
            return files::FileState::Wrong;
        }
        shelf_->touch(model->form.file);
        for (const auto& page : model->pages) {
            shelf_->touch(page.file);
            if (shelf_->size(page.file) != page.bytes) {
                return files::FileState::Busy;
            }
        }
        return files::FileState::Kept;
    }
    FilesRemoved run(const RemoveFiles& errand) {
        std::ranges::for_each(errand.files, [&](const auto& file) { shelf_->lock_away(file); });
        return {};
    }
    FilesRemoved run(const SweepFiles& errand) {
        for (const auto& file : shelf_->untouched_since(errand.untouched_since)) {
            if (!errand.needed.contains(file)) {
                shelf_->lock_away(file);
            }
        }
        shelf_->clear_locked(files::ShelfList::now() - kLockedFor);
        return {};
    }
    [[nodiscard]] FileWasRead run(const ReadFile& errand) {
        auto content = shelf_->read(errand.hash);
        return {errand.hash, content ? std::make_shared<const ByteBuffer>(*std::move(content)) : nullptr};
    }

    std::shared_ptr<Shelf> shelf_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<FileErrand> waiting_;
    std::vector<FileNews> news_;
    bool is_stopping_ = false;
    /// Last, so that all it uses is there before it starts.
    std::thread thread_;
};

}  // namespace vw::server
