#include <VWClient/Debug/MicrophoneLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <algorithm>
#include <chrono>
#include <format>
#include <utility>

namespace vw::client {
namespace {

constexpr std::chrono::seconds kFirstNote{2};
constexpr std::chrono::seconds kBetweenNotes{30};

double seconds(TimePoint from, TimePoint to) {
    return std::chrono::duration<double>{to - from}.count();
}

}  // namespace

void MicrophoneLog::press(bool is_on, TimePoint now) {
    StartupLog::write(is_on ? "The microphone was pressed on" : "The microphone was pressed off");
    pressed_at_ = is_on ? std::optional{now} : std::nullopt;
}

void MicrophoneLog::note(bool is_open, float loudness, std::uint64_t packets, TimePoint now) {
    if (is_open && !was_open_) {
        opened_at_ = now;
        next_note_ = now + kFirstNote;
        packets_before_ = packets;
        loudest_ = 0.0F;
        if (const auto pressed_at = std::exchange(pressed_at_, std::nullopt)) {
            StartupLog::write(std::format("The microphone is open, {:.2f} s after the press",
                                          seconds(*pressed_at, now)));
        }
    }
    if (is_open) {
        loudest_ = std::max(loudest_, loudness);
    }
    if (!is_open && was_open_) {
        write("was", packets, now);
    } else if (is_open && now >= next_note_) {
        write("is", packets, now);
        next_note_ = now + kBetweenNotes;
    }
    was_open_ = is_open;
}

void MicrophoneLog::write(const char* what, std::uint64_t packets, TimePoint now) {
    StartupLog::write(std::format("The microphone {} open for {:.1f} s, at most {:.3f} loud, {} "
                                  "packets of sound sent",
                                  what, seconds(opened_at_, now), loudest_,
                                  packets - packets_before_));
}

}  // namespace vw::client
