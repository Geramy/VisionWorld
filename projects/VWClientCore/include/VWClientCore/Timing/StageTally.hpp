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

/// In seconds, for each FrameStage.
using StageTimes = std::array<double, 6>;

/// Adds up what each stage took, and says it in one line.
class StageTally {
public:
    void add(const StageTimes& times);
    [[nodiscard]] bool empty() const { return times_.front().empty(); }
    /// The time that half of the pictures and 95 % of them did not exceed.
    [[nodiscard]] std::string summary() const;
    /// The stages of one picture that took at least a millisecond.
    [[nodiscard]] static std::string in_words(const StageTimes& times);

private:
    std::array<std::vector<double>, std::tuple_size_v<StageTimes>> times_;
};

}  // namespace vw::client
