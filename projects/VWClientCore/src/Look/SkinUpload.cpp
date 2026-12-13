#include <VWClientCore/Look/SkinUpload.hpp>

#include <utility>

namespace vw::client {

using files::FileState;

SkinUpload::State SkinUpload::bring(const Sha256::Digest& skin, TimePoint now) {
    if (skin_ != skin) {
        skin_ = skin;
        upload_.reset();
        begins_at_ = now;
    }
    if (!upload_) {
        if (now < begins_at_) {
            return State::Underway;
        }
        auto files = files_(skin);
        if (files.empty()) {
            return State::Refused;
        }
        upload_.emplace(link_, std::move(files));
    }
    upload_->tend(now);
    if (upload_->is_done()) {
        return State::Done;
    }
    const auto end = upload_->end();
    if (end == FileState::Busy || end == FileState::Full) {
        upload_.reset();
        begins_at_ = now + kPause;
        return State::Underway;
    }
    return end ? State::Refused : State::Underway;
}

}  // namespace vw::client
