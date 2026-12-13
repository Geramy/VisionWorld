#include <VWVoice/Trial/VoiceTrial.hpp>

#include <cmath>
#include <cstdio>
#include <utility>

namespace vw::voice {

double VoiceTrial::Figures::decibels() const {
    constexpr double kSilence = 1e-10;
    return 10.0 * std::log10(moments == 0 ? kSilence
                                          : energy / static_cast<double>(moments) + kSilence);
}

VoiceTrial::VoiceTrial(std::shared_ptr<net::PeerStreet> street,
                       std::array<std::vector<float>, kTrialParts.size()> sentences)
    : partner_(std::move(street)), sentences_(std::move(sentences)) {}

bool VoiceTrial::step(TimePoint now, float microphone_loudness, std::uint64_t packets_spoken) {
    if (is_over()) {
        return false;
    }
    const auto begins = !has_begun_;
    if (begins) {
        begin_part();
    }
    partner_.step(now);
    if (counts()) {
        auto& figures = figures_[part_];
        figures.energy += static_cast<double>(microphone_loudness) * microphone_loudness;
        ++figures.moments;
        figures.packets += packets_spoken - packets_before_;
    }
    packets_before_ = packets_spoken;
    if (partner_.is_speaking()) {
        return begins;
    }
    silent_since_ = silent_since_.value_or(now);
    if (now - *silent_since_ >= part().pause) {
        ++part_;
        has_begun_ = false;
    }
    return begins;
}

void VoiceTrial::begin_part() {
    has_begun_ = true;
    silent_since_.reset();
    partner_.set_repeats(part().repeats);
    partner_.say(std::move(sentences_[part_]));
}

bool VoiceTrial::counts() const {
    return part().words.empty() || part().repeats || partner_.is_speaking();
}

std::vector<std::string> VoiceTrial::in_words() const {
    std::vector<std::string> lines;
    for (std::size_t i = 0; i < kTrialParts.size(); ++i) {
        std::array<char, 160> line{};
        std::snprintf(line.data(), line.size(),
                      "Voice trial, %s: microphone %.1f dB, %llu packets sent in %llu moments",
                      std::string{kTrialParts[i].name}.c_str(), figures_[i].decibels(),
                      static_cast<unsigned long long>(figures_[i].packets),
                      static_cast<unsigned long long>(figures_[i].moments));
        lines.emplace_back(line.data());
    }
    return lines;
}

}  // namespace vw::voice
