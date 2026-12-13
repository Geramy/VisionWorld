#pragma once

#include <VWVoice/Trial/TrialPart.hpp>
#include <VWVoice/Trial/TrialPartner.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace vw::voice {

/// One minute in which the player finds out whether voices work on their headset, led by a
/// TrialPartner. It measures how much of the partner's voice comes back through the
/// microphone, with and without the system's echo cancellation. Not thread-safe.
class VoiceTrial {
public:
    /// What the microphone heard in one part while the partner's prepared words were played,
    /// or in the whole of a part without words.
    struct Figures {
        double energy = 0.0;
        std::uint64_t moments = 0;
        /// Packets that the player's neighbours got meanwhile. Nobody spoke, so all of them
        /// are echo, except where the partner repeats.
        std::uint64_t packets = 0;

        /// Against the loudest possible sound.
        [[nodiscard]] double decibels() const;
    };

    /// `sentences` has the sound of the words of each part, and is empty where there are
    /// none.
    VoiceTrial(std::shared_ptr<net::PeerStreet> street,
               std::array<std::vector<float>, kTrialParts.size()> sentences);

    /// Call every few milliseconds, with what VoiceExchange says of the microphone. True
    /// when the next part has begun.
    bool step(TimePoint now, float microphone_loudness, std::uint64_t packets_spoken);

    [[nodiscard]] bool is_over() const { return part_ == kTrialParts.size(); }
    /// What is going on. Not after the end.
    [[nodiscard]] const TrialPart& part() const { return kTrialParts[part_]; }
    [[nodiscard]] std::size_t part_number() const { return part_; }
    /// A line for each part. No word of what was said is in it.
    [[nodiscard]] std::vector<std::string> in_words() const;
    [[nodiscard]] const Figures& figures(std::size_t part) const { return figures_[part]; }

private:
    void begin_part();
    [[nodiscard]] bool counts() const;

    TrialPartner partner_;
    std::array<std::vector<float>, kTrialParts.size()> sentences_;
    std::array<Figures, kTrialParts.size()> figures_;
    std::size_t part_ = 0;
    /// When the words of this part were over.
    std::optional<TimePoint> silent_since_;
    bool has_begun_ = false;
    std::uint64_t packets_before_ = 0;
};

}  // namespace vw::voice
