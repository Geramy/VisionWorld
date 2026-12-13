#pragma once

#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Neighbours/LoopbackPeerLink.hpp>
#include <VWVoice/People/Talker.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <vector>

namespace vw::voice {

/// Somebody to talk to when nobody else is there: speaks prepared sentences, and repeats
/// what the player says a moment later, exactly as it would come from another headset.
/// What was said is kept for that moment only. Not thread-safe.
class TrialPartner {
public:
    static constexpr PlayerId kPlayer{~0ULL};
    static constexpr PlayerId kPartner{~0ULL - 1};
    static constexpr std::chrono::milliseconds kRepeatsAfter{2'000};

    explicit TrialPartner(std::shared_ptr<net::PeerStreet> street);

    /// Starts to say it at the normal speed, instead of what is being said.
    void say(std::vector<float> sound);
    [[nodiscard]] bool is_speaking() const { return said_ < sentence_.size(); }
    void set_repeats(bool repeats);

    void step(TimePoint now);

private:
    struct Remembered {
        TimePoint heard_at;
        packets::VWVoicePacket packet;
    };

    void speak(TimePoint now);
    void repeat(TimePoint now);

    net::LoopbackPeerLink link_;
    std::vector<float> sentence_;
    std::size_t said_ = 0;
    /// When the next 20 ms of the sentence are due.
    std::optional<TimePoint> due_;
    std::optional<Talker> talker_;
    /// Another for each sentence and each repetition of the microphone's.
    std::uint8_t stream_ = 0;
    bool repeats_ = false;
    std::optional<std::uint8_t> heard_stream_;
    std::deque<Remembered> memory_;
};

}  // namespace vw::voice
