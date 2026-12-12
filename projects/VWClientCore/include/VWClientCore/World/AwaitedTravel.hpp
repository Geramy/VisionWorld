#pragma once

#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::client {

/// The player's question to stand somewhere else, one at a time.
class AwaitedTravel {
public:
    using Question = packets::VWTravelRequestPacket;

    /// What to send, or nothing while an earlier question waits. `sequence` is that of the
    /// last move.
    [[nodiscard]] std::optional<Question> ask(const wire::WorldPosition& place,
                                              std::uint32_t sequence) {
        return awaited_ ? std::nullopt
                        : std::optional{Question::to_place(next(), sequence, place)};
    }
    [[nodiscard]] std::optional<Question> ask(PlayerId person, std::uint32_t sequence) {
        return awaited_ ? std::nullopt
                        : std::optional{Question::to_person(next(), sequence, person)};
    }

    /// True when the player stands at the new place now. Other answers than the awaited
    /// one mean nothing.
    [[nodiscard]] bool hear(const packets::VWTravelAnswerPacket& answer) {
        if (answer.request() != awaited_) {
            return false;
        }
        awaited_.reset();
        answer_ = answer;
        return answer.result() == packets::TravelResult::Granted;
    }

    [[nodiscard]] bool is_waiting() const { return awaited_.has_value(); }
    /// The answer, once.
    [[nodiscard]] std::optional<packets::VWTravelAnswerPacket> take_answer() {
        return std::exchange(answer_, std::nullopt);
    }

private:
    [[nodiscard]] std::uint32_t next() { return awaited_.emplace(++count_); }

    std::uint32_t count_ = 0;
    std::optional<std::uint32_t> awaited_;
    std::optional<packets::VWTravelAnswerPacket> answer_;
};

}  // namespace vw::client
