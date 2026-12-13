#include <VWClientCore/Import/ImportUpload.hpp>

#include <cstdint>
#include <utility>

namespace vw::client {

using files::FileState;

ImportUpload::ImportUpload(std::shared_ptr<FileLink> link, std::vector<FileLink::Sending> files)
    : link_(std::move(link)), files_(std::move(files)) {
    send(0);
}

ImportUpload::~ImportUpload() {
    if (at_ < files_.size()) {
        link_->forget(files_[at_].hash);
    }
}

void ImportUpload::send(std::size_t file) {
    at_ = file;
    if (at_ < files_.size()) {
        link_->send(files_[at_]);
    }
}

void ImportUpload::tend(TimePoint now) {
    if (again_at_) {
        if (now >= *again_at_) {
            again_at_.reset();
            send(0);
        }
        return;
    }
    if (end_ || at_ == files_.size()) {
        return;
    }
    const auto hash = files_[at_].hash;
    const auto end = link_->progress_of(hash).end;
    if (!end) {
        return;
    }
    link_->forget(hash);
    if (*end == FileState::Kept) {
        send(at_ + 1);
    } else if (*end == FileState::Busy && tries_ < kMostTries) {
        // Also when a page went from the world before the model that needs it was there.
        ++tries_;
        again_at_ = now + kPause;
    } else {
        end_ = end;
    }
}

float ImportUpload::share() const {
    std::uint64_t all = 0;
    std::uint64_t sent = 0;
    for (std::size_t i = 0; i < files_.size(); ++i) {
        const auto size = files_[i].content->size();
        all += size;
        sent += i < at_ ? size : i == at_ && !again_at_ ? link_->progress_of(files_[i].hash).sent : 0;
    }
    return all > 0 ? static_cast<float>(static_cast<double>(sent) / static_cast<double>(all)) : 1.0F;
}

std::string_view ImportUpload::words_for(FileState end) {
    switch (end) {
        case FileState::TooLarge:
            return "It is too large for the world.";
        case FileState::TooMuch:
            return "You have imported as much as you can for now. Take away something of yours or try again "
                   "tomorrow.";
        case FileState::Full:
            return "The world has no room for new things at the moment. Try again later.";
        case FileState::Busy:
            return "The world could not keep it just now. Try again in a moment.";
        case FileState::TakenAway:
            return "Those who run this world took this away, so it cannot be brought again.";
        case FileState::Wanted:
        case FileState::Kept:
        case FileState::Wrong:
        case FileState::Unknown:
        case FileState::Sought:
            break;
    }
    return "The world cannot read it.";
}

}  // namespace vw::client
