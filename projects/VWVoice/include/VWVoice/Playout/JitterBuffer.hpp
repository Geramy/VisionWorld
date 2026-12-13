#pragma once

#include <VWVoice/Playout/ArrivalSpread.hpp>
#include <VWVoice/Playout/PlayoutTally.hpp>
#include <VWVoice/Playout/ReceivedStep.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::voice {

/// Puts the packets of one speaker back in order and says what to play in each step of
/// 20 ms. It waits just long enough for late ones, longer on a bad connection.
class JitterBuffer {
public:
    /// What to play now. The packets stay valid until the next call of anything.
    struct Next {
        enum class Kind {
            Silence,
            Sound,    ///< `packet`
            Merge,    ///< `packet` and `after` in one step, to wait less from now on
            Recover,  ///< A lost packet, of which `after` knows something
            Conceal,  ///< Nothing is there
        };
        Kind kind = Kind::Silence;
        const ReceivedStep* packet = nullptr;
        const ReceivedStep* after = nullptr;
        /// The first sound after silence.
        bool begins = false;
    };

    void put(const ReceivedStep& packet);
    [[nodiscard]] Next take(TimePoint now);

    [[nodiscard]] const PlayoutTally& tally() const { return tally_; }

private:
    /// 640 ms. Whoever is further ahead starts anew.
    static constexpr std::int64_t kPlaces = 32;
    /// After this many steps without anything the speaker is taken to be silent.
    static constexpr int kMostConcealed = 5;
    /// When more than kEnoughSpare packets were always waiting for five seconds, one is
    /// merged away. Over Wi-Fi pauses of 150 ms can come seconds apart.
    static constexpr std::int64_t kEnoughSpare = 2;
    static constexpr int kStepsToJudge = 250;

    struct Place {
        /// Counted without end, unlike in the packet.
        std::int64_t step = -1;
        ReceivedStep packet;
    };

    [[nodiscard]] const ReceivedStep* at(std::int64_t step) const;
    [[nodiscard]] std::optional<std::int64_t> first_waiting() const;
    void start_stream(const ReceivedStep& packet);
    [[nodiscard]] Next start(TimePoint now);
    [[nodiscard]] Next play();
    [[nodiscard]] Next bridge_gap();
    [[nodiscard]] bool waits_too_long();

    std::array<Place, kPlaces> places_{};
    ArrivalSpread spread_;
    PlayoutTally tally_;
    std::optional<std::uint32_t> stream_;
    std::int64_t newest_ = 0;
    /// The step to be played next while somebody speaks.
    std::int64_t next_ = 0;
    bool is_playing_ = false;
    int concealed_ = 0;
    int judged_ = 0;
    std::int64_t fewest_spare_ = kPlaces;
};

}  // namespace vw::voice
