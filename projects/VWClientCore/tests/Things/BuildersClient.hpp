#pragma once

#include <VWClientCore/World/KnownCommunity.hpp>

#include "../World/Cities.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

/// Stands in for a WorldClient. The test plays the server.
struct BuildersClient {
    static constexpr PlayerId kPlayer{1};
    static constexpr PersonId kPerson{50};
    static inline const things::ThingSquare kSquare{.city = kCities.at(0, 0), .x = 0, .z = 0};

    std::uint32_t ask(const things::ThingRequest& deed) {
        asked.push_back(deed);
        const auto packet = all.request_for(deed);
        numbers.push_back(packet.request());
        return packet.request();
    }
    KnownCommunity& known() { return all; }
    const KnownLand& known_land() const { return all.land; }
    PlayerId player() const { return kPlayer; }

    void answer(std::size_t which, std::optional<land::Refusal> refusal, std::uint64_t made = 0) {
        all.land(refusal ? packets::VWLandAnswerPacket::refused(numbers[which], *refusal)
                         : packets::VWLandAnswerPacket::done(numbers[which], made));
    }
    void show(std::vector<things::Thing> things) {
        all.things(packets::VWThingsPacket{
            {.square = kSquare, .starts_over = true, .things = std::move(things)}});
    }

    KnownCommunity all;
    std::vector<things::ThingRequest> asked;
    std::vector<std::uint32_t> numbers;
};

}  // namespace vw::client
