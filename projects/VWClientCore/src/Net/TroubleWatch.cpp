#include <VWClientCore/Net/TroubleWatch.hpp>

namespace vw::client {

bool TroubleWatch::is_worth_telling(LinkHealth health, double now) {
    if (health == LinkHealth::Fine) {
        broken_since_.reset();
        not_fine_since_.reset();
        if (told_at_ && now - *told_at_ >= kReadingSeconds) {
            told_at_.reset();
        }
        return told_at_.has_value();
    }
    if (!not_fine_since_) {
        not_fine_since_ = now;
    }
    if (health == LinkHealth::Broken && !broken_since_) {
        broken_since_ = now;
    }
    const bool is_worth = (broken_since_ && now - *broken_since_ >= kBrokenSeconds) ||
                          now - *not_fine_since_ >= kWaitingSeconds;
    if (is_worth && !told_at_) {
        told_at_ = now;
    }
    return told_at_.has_value();
}

}  // namespace vw::client
