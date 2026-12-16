#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Menu/ControllerWorldCommand.h>
#include <VWClient/Options/Offer.hpp>
#include <VWClient/Options/OptionsLink.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClient/Options/OptionsScene.hpp>
#include <VWClientCore/Map/HeldPlace.hpp>
#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Options/BoardPlace.hpp>
#include <VWClientCore/Options/FollowedPerson.hpp>
#include <VWClientCore/Options/FollowedPlace.hpp>
#include <VWClientCore/Options/HoldStill.hpp>
#include <VWClientCore/Options/OptionPress.hpp>
#include <VWClientCore/Options/OptionSheet.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>
#include <VWClientCore/Ownership/LandDesk.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/PlateCover.hpp>

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

struct MenuLink;
class SideMenu;
class WaypointDesk;

/// Someone who pinches a thing and holds still gets to see what they can do with it.
class OptionsDesk {
public:
    using Scene = OptionsScene;

    /// All must outlive this.
    OptionsDesk(HandReader& hands, OptionsLink& link, LandLink& land);

    /// Reads pinches on the rows. Call it once a frame, before anyone walks with them.
    void press();

    /// Reads the hands that may click. Call it once a frame, after it is known which
    /// pinch walks, if any: that one opens nothing.
    void watch(std::optional<std::uint32_t> walking_pinch, const Scene& scene, float seconds);
    /// What the hands hold now does not count, and nothing stays open.
    void pause();
    void describe_for_lemon(const Scene& scene);

    /// What can be done with a place that the player held on a map, or whose sign they pinched.
    template <typename Held>
    void show(const std::optional<Held>& held, const Scene& scene) {
        if (held) {
            show(Offer::of(*held, scene, link_.options), scene);
        }
    }
    /// Opens an already-built offer immediately (e.g., quick-tap script interaction menu).
    void show(Offer offer, const Scene& scene);

    /// Reads commands for the option board and bottom buttons. True while they take over.
    [[nodiscard]] bool controller(const MenuLink& menu, SideMenu& toolbar, const WaypointDesk& waypoints,
                    const Scene& scene);
    [[nodiscard]] bool has_controller() const { return open_ && selected_; }
    void close() { open_.reset(); selected_.reset(); }

    /// The borders stay where they are in a scene that begins somewhere else.
    void carry(const SceneMove& move) {
        if (open_) {
            open_->borders = LandBorders::carried(open_->borders, move);
        }
    }

    [[nodiscard]] std::optional<OptionsMoment> moment() const;
    /// Fills while a pinch becomes a hold. Empty when there is nothing to do there.
    [[nodiscard]] HoldRing ring() const;

private:
    struct Surroundings {
        HeadPose head;
        wire::WorldPosition here;
        PlateCover hung;
        BoardFit fit;
        wire::Vec3 moved{};
    };

    struct Open {
        Open(Offer offered, const Surroundings& around);

        void hang(const Surroundings& around) {
            board = place.hang(thing(), shown(), around.head, around.hung, around.fit);
            board.move_by(around.moved);
        }
        [[nodiscard]] OptionLook shown() const {
            return {.rows = sheet.shown().size() + (sheet.has_more() ? 1 : 0),
                    .has_note = !offer.note.empty()};
        }
        [[nodiscard]] BoardPlace::Thing thing() const;

        Offer offer;
        OptionSheet sheet{offer.options};
        std::optional<FollowedPerson> person;
        /// On the ground. The rows do not move with it, or nobody could read them.
        std::optional<FollowedPlace> spot;
        BoardPlace place;
        OptionBoard board;
        std::uint32_t number = 0;
        LandBorders::Steps borders;
        /// The page and the row that they are for.
        std::pair<std::uint32_t, std::optional<std::size_t>> lit;
    };

    /// The one that can become a hold, if any.
    [[nodiscard]] const std::optional<Pinch>& clicking_pinch();
    void look_around(const Scene& scene);
    /// Stays beside a person who walks on, and the ring on the place while the player does.
    void follow(const Scene& scene, float seconds);
    /// Takes in what the server says about the land there.
    void hear_of_land(const Scene& scene, float seconds);
    void tell(std::string words) const;
    void ask_about_land(const Target& target);
    void open(Offer offer, const Scene& scene);
    void show_page();
    [[nodiscard]] std::optional<std::size_t> selected_row() const;
    void read_controller_row(VWControllerWorldCommand command);
    /// Lights the borders of the land, and of the pieces that can be chosen.
    void light(const Scene& scene);
    void choose(std::size_t row);
    void show_steps(const Option& option);

    HandReader& hands_;
    OptionsLink& link_;
    LandDesk land_;
    HoldStill hold_;
    OptionPress press_;
    HeldPinches clicking_;
    Offer offer_;
    /// Held long enough, and nothing to show yet.
    bool is_waiting_ = false;
    Surroundings around_;
    wire::Vec3 moved_offset_{};
    std::optional<Open> open_;
    std::optional<std::size_t> selected_;
    std::uint32_t pages_ = 0;
};

}  // namespace vw::client
