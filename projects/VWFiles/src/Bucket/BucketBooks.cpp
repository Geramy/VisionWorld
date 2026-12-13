#include <VWFiles/Bucket/BucketBooks.hpp>

#include <algorithm>

namespace vw::files {

std::optional<BucketBooks::Step> BucketBooks::step_for(const File& file) {
    if (file.wish == Wish::Erase) {
        return file.is_there   ? std::optional{Step::Erase}
               : file.has_mark ? std::optional{Step::TakeMark}
                               : std::nullopt;
    }
    if (!file.is_there) {
        return Step::Upload;
    }
    const bool needs_mark = file.wish == Wish::Lock;
    if (needs_mark == file.has_mark) {
        return std::nullopt;
    }
    return needs_mark ? Step::SetMark : Step::TakeMark;
}

BucketBooks::File& BucketBooks::file(const FileHash& hash, std::uint64_t size) {
    auto& file = files_.try_emplace(hash).first->second;
    if (file.size == 0) {
        file.size = size;
        used_ += size;
    }
    return file;
}

void BucketBooks::look_at(const FileHash& hash) {
    const auto found = files_.find(hash);
    if (step_for(found->second)) {
        open_.insert(hash);
        return;
    }
    open_.erase(hash);
    if (found->second.wish == Wish::Erase) {
        used_ -= found->second.size;
        files_.erase(found);
    }
}

void BucketBooks::want(const FileHash& hash, std::uint64_t size, Wish wish, Time now) {
    auto& wanted = file(hash, size);
    if (wish == Wish::Lock && wanted.wish != Wish::Lock) {
        wanted.locked_at = now;
    }
    wanted.wish = wish;
    wanted.touched = now;
    wanted.is_decided = true;
    look_at(hash);
}

void BucketBooks::found_here(const FileHash& hash, std::uint64_t size) {
    file(hash, size).touched = ShelfList::now();
    look_at(hash);
}

void BucketBooks::found_there(const FileHash& hash, std::uint64_t size, Time changed_at) {
    auto& found = file(hash, size);
    found.is_there = true;
    found.touched = std::max(found.touched, changed_at);
    look_at(hash);
}

void BucketBooks::found_mark(const FileHash& hash, Time locked_at) {
    const auto found = files_.find(hash);
    if (found == files_.end()) {
        // A mark without a file was forgotten.
        files_.emplace(hash, File{.wish = Wish::Erase, .has_mark = true});
    } else {
        auto& marked = found->second;
        marked.has_mark = true;
        if (!marked.is_decided) {
            marked.wish = Wish::Lock;
            marked.locked_at = locked_at;
        }
    }
    look_at(hash);
}

void BucketBooks::touch(const FileHash& hash, Time now) {
    if (const auto found = files_.find(hash); found != files_.end()) {
        found->second.touched = now;
    }
}

std::optional<BucketBooks::Task> BucketBooks::next() {
    if (open_.empty()) {
        return std::nullopt;
    }
    const auto after = open_.upper_bound(last_);
    last_ = after != open_.end() ? *after : *open_.begin();
    return Task{last_, *step_for(files_.at(last_))};
}

void BucketBooks::done(const Task& task) {
    // An upload may end after nobody wanted the file any more.
    auto& changed = files_.try_emplace(task.hash, File{.wish = Wish::Erase}).first->second;
    switch (task.step) {
        case Step::Upload: changed.is_there = true; break;
        case Step::Erase: changed.is_there = false; break;
        case Step::SetMark: changed.has_mark = true; break;
        case Step::TakeMark: changed.has_mark = false; break;
    }
    look_at(task.hash);
}

void BucketBooks::lost(const FileHash& hash) {
    if (const auto found = files_.find(hash); found != files_.end() && !found->second.is_there) {
        found->second.wish = Wish::Erase;
        look_at(hash);
    }
}

void BucketBooks::missed(const FileHash& hash) {
    if (const auto found = files_.find(hash); found != files_.end()) {
        found->second.is_there = false;
        lost(hash);
    }
}

std::optional<std::uint64_t> BucketBooks::size(const FileHash& hash) const {
    const auto found = files_.find(hash);
    return found != files_.end() && found->second.wish == Wish::Keep ? std::optional{found->second.size}
                                                                     : std::nullopt;
}

bool BucketBooks::is_locked(const FileHash& hash) const {
    const auto found = files_.find(hash);
    return found != files_.end() && found->second.wish != Wish::Keep;
}

bool BucketBooks::is_there(const FileHash& hash) const {
    const auto found = files_.find(hash);
    return found != files_.end() && found->second.is_there;
}

std::vector<FileHash> BucketBooks::untouched_since(Time time) const {
    std::vector<FileHash> names;
    for (const auto& [name, file] : files_) {
        if (file.wish == Wish::Keep && file.touched < time) {
            names.push_back(name);
        }
    }
    return names;
}

std::vector<FileHash> BucketBooks::locked_before(Time time) const {
    std::vector<FileHash> names;
    for (const auto& [name, file] : files_) {
        if (file.wish == Wish::Lock && file.locked_at < time) {
            names.push_back(name);
        }
    }
    return names;
}

}  // namespace vw::files
