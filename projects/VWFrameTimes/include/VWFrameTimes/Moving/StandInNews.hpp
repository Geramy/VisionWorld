#pragma once

#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace vw::frame_times {

/// Tells a ThingsLink what a server would: the things of a town.
class StandInNews {
public:
    explicit StandInNews(const client::ThingsMoment& town) : known_{.things = {town}} {}

    // What ThingsLink::run() asks of a client.
    [[nodiscard]] std::uint32_t ask(const things::ThingRequest&) { return 0; }
    [[nodiscard]] auto& known() { return known_; }
    [[nodiscard]] const auto& known_land() const { return known_.land; }
    [[nodiscard]] PlayerId player() const { return PlayerId{1}; }

private:
    struct Land {
        [[nodiscard]] std::vector<packets::VWLandAnswerPacket> take_answers_to(
            const std::map<std::uint32_t, std::uint32_t>&) {
            return {};
        }
        [[nodiscard]] std::optional<PersonId> person_of(PlayerId) const { return PersonId{1}; }
    };
    struct Things {
        const client::ThingsMoment& town;

        [[nodiscard]] std::uint64_t change_count() const { return 1 + town.squares.size(); }
        [[nodiscard]] const client::KnownThings::Squares& squares() const { return town.squares; }
        [[nodiscard]] const client::KnownThings::Owners& owners() const { return town.owners; }
    };
    struct Known {
        Land land;
        Things things;
    };

    Known known_;
};

}  // namespace vw::frame_times
