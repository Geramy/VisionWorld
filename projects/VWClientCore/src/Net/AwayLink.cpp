#include <VWClientCore/Net/AwayLink.hpp>

#include <utility>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::chrono::milliseconds kBetweenLooks{250};

}  // namespace

void AwayLink::sleep(std::chrono::milliseconds patience) {
    std::unique_lock lock{mutex_};
    is_asleep_ = true;
    asleep_since_ = Clock::now();
    changed_.notify_all();
    changed_.wait_for(lock, patience, [this] { return !has_visit_; });
}

void AwayLink::wake() {
    const std::scoped_lock lock{mutex_};
    if (is_asleep_.exchange(false)) {
        ++renewals_;
        changed_.notify_all();
    }
}

void AwayLink::renew() {
    const std::scoped_lock lock{mutex_};
    ++renewals_;
    changed_.notify_all();
}

void AwayLink::draws() {
    if (!is_asleep_) {
        return;
    }
    const std::scoped_lock lock{mutex_};
    if (is_asleep_ && Clock::now() - asleep_since_ > kLastPictures) {
        is_asleep_ = false;
        changed_.notify_all();
    }
}

AwayLink::Stay::Stay(AwayLink& link) : link_(link), asked_at_(Clock::now()) {
    const std::scoped_lock lock{link_.mutex_};
    link_.has_visit_ = true;
    renewals_ = link_.renewals_;
}

AwayLink::Stay::~Stay() {
    const std::scoped_lock lock{link_.mutex_};
    link_.has_visit_ = false;
    link_.changed_.notify_all();
}

void AwayLink::Stay::begin() { asked_at_ = Clock::now(); }

bool AwayLink::Stay::may_go_on(TimePoint now) {
    const auto stood_still = now - std::exchange(asked_at_, now) >= kStoodStill;
    const std::scoped_lock lock{link_.mutex_};
    was_called_off_ |= stood_still || link_.is_asleep_ || renewals_ != link_.renewals_;
    return !was_called_off_;
}

void AwayLink::wait_until_awake(const std::stop_token& stop) {
    std::unique_lock lock{mutex_};
    for (auto looked_at = Clock::now(); is_asleep_ && !stop.stop_requested();) {
        changed_.wait_for(lock, stop, kBetweenLooks, [this] { return !is_asleep_; });
        const auto now = Clock::now();
        if (now - std::exchange(looked_at, now) >= kStoodStill) {
            is_asleep_ = false;
        }
    }
}

void AwayLink::pause(const std::stop_token& stop, std::chrono::milliseconds time) {
    std::unique_lock lock{mutex_};
    const auto known = renewals_;
    changed_.wait_for(lock, stop, time, [&] { return renewals_ != known; });
}

}  // namespace vw::client
