#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <deque>
#include <mutex>
#include <optional>

namespace vw::client {

/// Hands what the hands hold from the thread that hears of it to the one that draws. A pinch
/// that began and ended between two frames still comes, or a button would miss it when the
/// first thread is busy and hears of both at once.
class PinchQueue {
public:
    void put(const HeldPinches& held) {
        const std::scoped_lock lock{mutex_};
        if (!waiting_.empty() && are_same(waiting_.back(), held)) {
            waiting_.back() = held;
        } else {
            waiting_.push_back(held);
        }
    }

    /// Once a frame. Empty when nothing new has come.
    [[nodiscard]] std::optional<HeldPinches> take() {
        const std::scoped_lock lock{mutex_};
        if (waiting_.empty()) {
            return std::nullopt;
        }
        const auto next = waiting_.front();
        waiting_.pop_front();
        return next;
    }

private:
    [[nodiscard]] static bool are_same(const HeldPinches& a, const HeldPinches& b) {
        const auto number = [](const std::optional<Pinch>& pinch) { return pinch ? pinch->number : 0; };
        return number(a.walking) == number(b.walking) && number(a.other) == number(b.other);
    }

    std::mutex mutex_;
    std::deque<HeldPinches> waiting_;
};

}  // namespace vw::client
