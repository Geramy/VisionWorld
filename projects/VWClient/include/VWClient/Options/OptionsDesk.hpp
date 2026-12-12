#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Options/OptionsLink.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClientCore/Map/HeldPlace.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Options/HoldStill.hpp>
#include <VWClientCore/Options/OptionPress.hpp>
#include <VWClientCore/Options/OptionSheet.hpp>
#include <VWClientCore/Options/Target.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>
#include <VWClientCore/Ownership/LandDesk.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/AvatarPose.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// Someone who pinches a thing and holds still gets to see what they can do with it.
class OptionsDesk {
public:
    /// Where the player is, and what is around them.
    struct Scene {
        RoomPlacement room;
        HeadPose head;
        wire::WorldPosition here;
        std::span<const AvatarPose> people;
        const WorldGround& ground;
        wire::WorldPosition origin;
    };

    /// All must outlive this.
    OptionsDesk(HandReader& hands, OptionsLink& link, LandLink& land);

    /// Reads pinches on the rows. Call it once a frame, before anyone walks with them.
    void press();

    /// Reads the hand that could walk, if any, and whether it does. Call it once a frame
    /// after that is known.
    void watch(const std::optional<Pinch>& hand, bool is_walking, const Scene& scene,
               float seconds);

    /// What can be done with a place that the player held on a map.
    void show(const HeldPlace& held, const Scene& scene);

    void close() { open_.reset(); }

    [[nodiscard]] std::optional<OptionsMoment> moment() const;
    /// Fills while a pinch becomes a hold. Empty when there is nothing to do there.
    [[nodiscard]] HoldRing ring() const;

private:
    /// What a pinch began on, and what can be done there.
    struct Offer {
        std::uint32_t pinch = 0;
        /// From the eyes to the thing, and how far in front of them it is seen.
        Ray look;
        float metres = 0.0F;
        Target target;
        std::vector<Option> options;
        /// The option whose steps these are. Empty for the first list.
        std::string step;
    };

    struct Open {
        Open(Offer offered, const HeadPose& from);

        Offer offer;
        HeadPose head;
        OptionSheet sheet{offer.options};
        OptionBoard board;
        std::uint32_t number = 0;
        LandBorders::Steps borders;
    };

    /// Takes in what the server says about the land there.
    void hear_of_land(const Scene& scene);
    void ask_about_land(const Target& target);
    [[nodiscard]] static bool is_worth_showing(const Offer& offer) {
        return !offer.options.empty() || offer.target.land;
    }
    [[nodiscard]] Offer offer(const Pinch& pinch, const Scene& scene) const;
    void open(Offer offer, const Scene& scene);
    void show_page();
    void choose(std::size_t row);
    void show_steps(const Option& option);

    HandReader& hands_;
    OptionsLink& link_;
    LandDesk land_;
    HoldStill hold_;
    OptionPress press_;
    Offer offer_;
    /// Held long enough, and nothing to show yet.
    bool is_waiting_ = false;
    std::optional<Open> open_;
    std::uint32_t pages_ = 0;
};

}  // namespace vw::client
