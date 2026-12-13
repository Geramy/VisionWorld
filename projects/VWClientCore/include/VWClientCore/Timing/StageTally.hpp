#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace vw::client {

/// What the drawing thread does for a picture, in this order.
enum class FrameStage : std::size_t {
    Moving,
    /// Until the headset hands over something to draw on.
    Waiting,
    Head,
    OwnBody,
    Drawing,
    HandingOver,
};

using StageNames = std::array<const char*, 6>;
inline constexpr StageNames kFrameStages{
    "moving the world", "waiting for a picture to draw on", "finding the head", "own body", "drawing",
    "handing over"};
/// Corners of the next pass may overlap pixels of the one before.
using ChipStageNames = std::array<const char*, 4>;
inline constexpr ChipStageNames kChipStages{
    "corners of the world", "its pixels", "corners of the areas to look at", "their pixels"};

/// Adds up what each of some named stages took, and says it in one line.
template <const auto& kNames>
class StageTally {
public:
    /// In seconds, for each name.
    using Times = std::array<double, kNames.size()>;

    void add(const Times& times);
    [[nodiscard]] bool empty() const { return times_.front().empty(); }
    /// The time that half of the pictures and 95 % of them did not exceed.
    [[nodiscard]] std::string summary() const;
    /// The stages of one picture that took at least a millisecond.
    [[nodiscard]] static std::string in_words(const Times& times);

private:
    std::array<std::vector<double>, kNames.size()> times_;
};

extern template class StageTally<kFrameStages>;
extern template class StageTally<kChipStages>;

using FrameStageTally = StageTally<kFrameStages>;
using StageTimes = FrameStageTally::Times;
using ChipStageTally = StageTally<kChipStages>;
using ChipTimes = ChipStageTally::Times;

}  // namespace vw::client
