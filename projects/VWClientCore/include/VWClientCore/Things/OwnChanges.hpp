#pragma once

#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::client {

/// What the player did to things and the server has not shown yet. They see it at once, and
/// it is taken back when the server refuses.
class OwnChanges {
public:
    /// One change with all that it takes to undo it.
    struct Change {
        /// Empty for a new thing.
        std::optional<things::Thing> before{};
        /// Empty for one that is taken away.
        std::optional<things::Thing> after{};
        land::CityPlace city{};

        /// The one of them that there is.
        [[nodiscard]] ThingId thing() const { return before ? before->id : after->id; }
        [[nodiscard]] things::ThingRequest request() const;
    };

    /// The server was asked for it, with that number.
    void add(std::uint32_t number, const Change& change);
    /// `made` is the id of a new thing. Returns the change, with that id in it, or nothing when
    /// it was another that asked.
    std::optional<Change> hear(std::uint32_t number, bool is_stored, ThingId made);
    /// Forgets what the server shows by now, and what it will never show. Call it once a frame.
    void update(const KnownThings::Squares& squares, float seconds);

    /// What the player sees now. `held` is in their hand, if anything is.
    [[nodiscard]] ThingsMoment over(const KnownThings::Squares& squares,
                                    const std::optional<CityThing>& held) const;

    [[nodiscard]] bool empty() const { return waiting_.empty(); }
    /// The server has not answered all yet.
    [[nodiscard]] bool has_unanswered() const;

private:
    struct Waiting {
        std::uint32_t number = 0;
        Change change;
        bool is_stored = false;
        float seconds = 0.0F;
    };

    /// The answer can take long, and never comes when the connection breaks.
    static constexpr float kLostSeconds = 60.0F;
    /// The server tells everyone soon after it answers.
    static constexpr float kToldSeconds = 3.0F;

    [[nodiscard]] static bool is_shown(const Change& change, const KnownThings::Squares& squares);

    /// The newest last.
    std::vector<Waiting> waiting_;
};

}  // namespace vw::client
