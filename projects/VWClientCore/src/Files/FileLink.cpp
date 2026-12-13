#include <VWClientCore/Files/FileLink.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

void FileLink::send(Sending file) {
    const std::scoped_lock lock{mutex_};
    std::erase_if(sending_, [&](const Sent& one) { return one.file.hash == file.hash; });
    sending_.push_back({.file = std::move(file), .progress = {}});
}

FileLink::Progress FileLink::progress_of(const files::FileHash& hash) const {
    const std::scoped_lock lock{mutex_};
    const auto found = std::ranges::find(sending_, hash, [](const Sent& one) { return one.file.hash; });
    return found != sending_.end() ? found->progress : Progress{.sent = 0, .end = files::FileState::Unknown};
}

void FileLink::forget(const files::FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    std::erase_if(sending_, [&](const Sent& one) { return one.file.hash == hash; });
}

void FileLink::fetch(const Fetching& file) {
    const std::scoped_lock lock{mutex_};
    if (std::ranges::find(fetching_, file.hash, &Fetching::hash) == fetching_.end()) {
        fetching_.push_back(file);
    }
}

std::optional<FileLink::Fetched> FileLink::take_fetched(const files::FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    auto file = fetched_.extract(hash);
    return file ? std::optional{std::move(file.mapped())} : std::nullopt;
}

std::optional<FileLink::Sending> FileLink::next_to_send() const {
    const std::scoped_lock lock{mutex_};
    const auto found = std::ranges::find_if(sending_, [](const Sent& one) { return !one.progress.end; });
    return found != sending_.end() ? std::optional{found->file} : std::nullopt;
}

void FileLink::note(const files::FileHash& hash, const Progress& progress) {
    const std::scoped_lock lock{mutex_};
    const auto found = std::ranges::find(sending_, hash, [](const Sent& one) { return one.file.hash; });
    if (found != sending_.end()) {
        found->progress = progress;
    }
}

std::optional<FileLink::Fetching> FileLink::next_to_fetch() const {
    const std::scoped_lock lock{mutex_};
    return fetching_.empty() ? std::nullopt : std::optional{fetching_.front()};
}

void FileLink::settle(Fetched file) {
    const std::scoped_lock lock{mutex_};
    std::erase_if(fetching_, [&](const Fetching& one) { return one.hash == file.hash; });
    fetched_.insert_or_assign(file.hash, std::move(file));
}

}  // namespace vw::client
