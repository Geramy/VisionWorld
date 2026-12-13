#include <VWVoice/Playout/JitterBuffer.hpp>

#include <VWVoice/Codec/Sound.hpp>

#include <algorithm>

namespace vw::voice {

void JitterBuffer::put(const ReceivedStep& packet) {
    if (stream_ != packet.stream) {
        start_stream(packet);
    }
    auto step = newest_ + static_cast<std::int16_t>(
                              static_cast<std::uint16_t>(packet.step - newest_));
    if (step >= newest_ + kPlaces && is_playing_ && step >= next_ + kPlaces) {
        start_stream(packet);
        step = newest_;
    }
    auto& place = places_[static_cast<std::size_t>(step % kPlaces)];
    if ((is_playing_ && step < next_) || step <= newest_ - kPlaces || place.step == step) {
        ++tally_.useless;
        return;
    }
    place = {step, packet};
    newest_ = std::max(newest_, step);
    spread_.add(packet.arrived_at.time_since_epoch() - step * kStep);
}

void JitterBuffer::start_stream(const ReceivedStep& packet) {
    stream_ = packet.stream;
    places_.fill({});
    spread_.clear();
    // Far from 0, so that packets from before the first one do not count below it.
    newest_ = (std::int64_t{1} << 32) + packet.step;
    next_ = 0;
    is_playing_ = false;
}

const ReceivedStep* JitterBuffer::at(std::int64_t step) const {
    const auto& place = places_[static_cast<std::size_t>(step % kPlaces)];
    return place.step == step ? &place.packet : nullptr;
}

std::optional<std::int64_t> JitterBuffer::first_waiting() const {
    std::optional<std::int64_t> first;
    for (const auto& place : places_) {
        if (place.step >= next_ && (!first || place.step < *first)) {
            first = place.step;
        }
    }
    return first;
}

JitterBuffer::Next JitterBuffer::take(TimePoint now) { return is_playing_ ? play() : start(now); }

JitterBuffer::Next JitterBuffer::start(TimePoint now) {
    const auto first = first_waiting();
    if (!first || now.time_since_epoch() < spread_.play_at() + *first * kStep) {
        return {};
    }
    is_playing_ = true;
    concealed_ = 0;
    judged_ = 0;
    fewest_spare_ = kPlaces;
    next_ = *first + 1;
    ++tally_.played;
    return {Next::Kind::Sound, at(*first), nullptr, true};
}

JitterBuffer::Next JitterBuffer::play() {
    const auto* packet = at(next_);
    if (packet == nullptr) {
        return bridge_gap();
    }
    concealed_ = 0;
    ++next_;
    ++tally_.played;
    if (const auto* after = at(next_); after != nullptr && waits_too_long()) {
        ++next_;
        ++tally_.merged;
        return {Next::Kind::Merge, packet, after};
    }
    return {Next::Kind::Sound, packet};
}

JitterBuffer::Next JitterBuffer::bridge_gap() {
    const auto first = first_waiting();
    if (first && at(*first)->begins) {
        // Nothing is missing: the speaker was silent in between.
        is_playing_ = false;
        return {};
    }
    if (!first && concealed_ == kMostConcealed) {
        is_playing_ = false;
        return {};
    }
    ++concealed_;
    if (!first) {
        // Not lost but late, so the rest is played later.
        ++tally_.concealed;
        return {Next::Kind::Conceal};
    }
    ++next_;
    if (*first == next_) {
        ++tally_.recovered;
        return {Next::Kind::Recover, nullptr, at(*first)};
    }
    ++tally_.concealed;
    return {Next::Kind::Conceal};
}

bool JitterBuffer::waits_too_long() {
    fewest_spare_ = std::min(fewest_spare_, newest_ - next_ + 1);
    if (++judged_ < kStepsToJudge) {
        return false;
    }
    const bool has_too_many = fewest_spare_ > kEnoughSpare;
    judged_ = 0;
    fewest_spare_ = kPlaces;
    return has_too_many;
}

}  // namespace vw::voice
