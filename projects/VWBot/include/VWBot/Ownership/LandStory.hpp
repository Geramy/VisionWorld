#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/GroupRequest.hpp>
#include <VWShared/Land/LandRequest.hpp>
#include <VWShared/Movement/StandingHeight.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// What two people do with a city: Ann claims it, gives a parcel to Bob and one to a
/// group that he joins, and closes a third. She renames the city, and Bob lets another
/// parcel go. Anyone can look later whether it is all still so. Both must have entered the
/// world and stand where they arrived.
template <typename Transport>
class LandStory {
public:
    using Client = client::WorldClient<Transport>;

    /// Where the story takes place.
    struct Scene {
        land::CityPlace city;
        /// Seconds that the server lets pass between two travels.
        std::chrono::milliseconds time_between_travels{5'000};
    };

    LandStory(Client& ann, Client& bob, const Scene& scene,
              typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), scene_(scene), story_(std::move(let_time_pass)) {}

    /// Returns what went wrong.
    [[nodiscard]] std::vector<std::string> build() {
        const auto bob = id_of(bob_);
        const auto city = ask(ann_, land::ClaimCity{.place = scene_.city, .name = "Old"}, "claim");
        ask(ann_, land::RenameCity{.area = AreaId{city}, .name = kCity}, "rename");
        const auto bobs = split(city, kBobs);
        const auto clubs = split(city, kClubs);
        const auto closed = split(city, kClosed);
        ask(ann_, land::GiveArea{.area = AreaId{bobs}, .to = bob}, "give to Bob");
        const auto club = ask(ann_, land::FoundGroup{.name = kClub}, "found a group");
        ask(ann_, land::InvitePerson{.group = GroupId{club}, .person = bob}, "invite Bob");
        ask(bob_, land::JoinGroup{.group = GroupId{club}}, "join");
        ask(ann_, land::GiveArea{.area = AreaId{clubs}, .to = GroupId{club}}, "give to the group");
        ask(ann_, land::GiveRight{.area = AreaId{closed}, .to = land::Everyone{}, .grant = {}},
            "close a parcel");
        ask(ann_, land::GiveRight{.area = AreaId{closed}, .to = bob, .grant = kBuild},
            "let Bob build");
        const auto returned = split(city, kReturned);
        ask(ann_, land::GiveArea{.area = AreaId{returned}, .to = bob}, "give Bob another");
        let_go(bob_, AreaId{returned});
        return story_.take_problems();
    }

    /// Returns what is not as `build` left it.
    [[nodiscard]] std::vector<std::string> verify() {
        expect("Ann has the city and the parcel of the group", [&] {
            return owns(ann_, land::Tile{.x = 40, .z = 40}) && owns(ann_, kClosed) &&
                   owns(ann_, kClubs) && !owns(ann_, kBobs);
        });
        expect("Bob has his parcel and that of the group", [&] {
            return owns(bob_, kBobs) && owns(bob_, kClubs) && !owns(bob_, kClosed) &&
                   !owns(bob_, kReturned) && owns(ann_, kReturned);
        });
        expect("Bob is in the group", [&] {
            return std::ranges::any_of(
                bob_.known_land().groups(), [](const land::OwnGroup& group) {
                    return group.name == kClub && !group.is_invitation;
                });
        });
        travel(bob_, kBesideClosed);
        expect("Bob reads who owns what", [&] {
            const auto plan = bob_.known_land().city_at(scene_.city);
            return plan && plan->name == kCity && is_owner(*plan, kBobs, bob_) &&
                   is_owner(*plan, kClosed, ann_);
        });
        const auto question = bob_.ask(wire::WorldPosition{
            scene_.city.x, scene_.city.z, wire::Vec3{16 * 16.0F + 8.0F, 0.0F, 24 * 16.0F + 8.0F}});
        expect("Bob learns that the parcel is closed", [&] {
            const auto answer = bob_.known().land.take_facts();
            return answer && answer->request() == question &&
                   answer->facts().state == land::LandState::Closed;
        });
        expect_border(bob_, "Bob stays out of the closed parcel", false);
        expect("Bob hears why", [&] { return bob_.known().land.take_closed_land().has_value(); });
        travel(ann_, kBesideClosed);
        expect_border(ann_, "Ann enters her closed parcel", true);
        verify_rights();
        return story_.take_problems();
    }

private:
    static constexpr const char* kCity = "Story";
    static constexpr const char* kClub = "Readers";

    /// The lowest corners of parcels of 64 m. All but one lie at the edge of the city, as land
    /// that nobody could reach cannot be given away.
    static constexpr std::int32_t kParcelTiles = 4;
    static constexpr land::Tile kBobs{.x = 0, .z = 16};
    static constexpr land::Tile kClubs{.x = 0, .z = 24};
    static constexpr land::Tile kClosed{.x = 16, .z = 24};
    static constexpr land::Tile kReturned{.x = 0, .z = 32};
    static constexpr land::Grant kBuild{.actions = {land::Action::Build}, .term = {}};
    static constexpr float kStepMetres = 0.1F;

    /// 12 m from the closed parcel, in the middle of its side.
    struct Spot {
        float x;
        float z;
    };
    static constexpr Spot kBesideClosed{16 * 16.0F - 12.0F, 24 * 16.0F + 32.0F};

    [[nodiscard]] static PersonId id_of(const Client& client) {
        return Storyteller<Transport>::person_of(client);
    }

    std::uint64_t split(std::uint64_t city, const land::Tile& corner) {
        return ask(ann_, land::SplitArea{.area = AreaId{city},
                                         .piece = land::TileSet::rectangle(corner, kParcelTiles,
                                                                           kParcelTiles)},
                   "split");
    }

    template <typename Deed>
    std::uint64_t ask(Client& who, const Deed& deed, const std::string& what) {
        return story_.ask(who, deed, what);
    }

    /// The server wants to hear it twice, with some time between.
    void let_go(Client& who, AreaId area) {
        const auto first = story_.answer_to(who, land::LetGo{.area = area}, "let go");
        if (first && first->refusal() != land::Refusal::AskedOnce) {
            story_.complain("the server does not ask again before land is lost");
        }
        for (auto waited = std::chrono::milliseconds{}; waited < std::chrono::seconds{2};) {
            waited += story_.let_time_pass();
        }
        ask(who, land::LetGo{.area = area}, "let go for good");
    }

    /// Ann reads what she gave on the closed parcel, and Bob does not.
    void verify_rights() {
        const auto& own = *ann_.known_land().own_land();
        const auto closed = std::ranges::find_if(own, [&](const auto& area) {
            return area.place == scene_.city && area.tiles.contains(kClosed);
        });
        if (closed == own.end()) {
            return;
        }
        const auto area = closed->area;
        const auto anns = access_of(ann_, area, "Ann");
        const std::vector<land::LandAccess::Given> given{
            {.to = id_of(bob_), .grant = kBuild, .name = "Bob"}};
        if (anns && (anns->refusal() || anns->access().given != given)) {
            story_.complain("Ann does not read the rights that she gave");
        }
        const auto bobs = access_of(bob_, area, "Bob");
        if (bobs && bobs->refusal() != land::Refusal::NotYours) {
            story_.complain("Bob reads rights that are not his to know");
        }
    }

    std::optional<packets::VWLandAccessPacket> access_of(Client& who, AreaId area,
                                                         const std::string& name) {
        const auto question = who.ask(area);
        std::optional<packets::VWLandAccessPacket> answer;
        expect(name + " hears about the rights", [&] {
            answer = who.known().land.take_access();
            return answer && answer->request() == question;
        });
        return answer;
    }

    [[nodiscard]] bool owns(const Client& who, const land::Tile& tile) const {
        return std::ranges::any_of(*who.known_land().own_land(), [&](const auto& area) {
            return area.place == scene_.city && area.tiles.contains(tile);
        });
    }

    [[nodiscard]] static bool is_owner(const land::CityPlan& plan, const land::Tile& tile,
                                       const Client& client) {
        const auto* owner = plan.is_claimed() ? plan.owner_of(plan.at(tile)) : nullptr;
        return owner != nullptr && owner->who == land::LandOwner{id_of(client)};
    }

    void travel(Client& who, const Spot& spot) {
        who.travel_to(wire::WorldPosition{scene_.city.x, scene_.city.z,
                                          wire::Vec3{spot.x, 0.0F, spot.z}});
        std::optional<packets::VWTravelAnswerPacket> answer;
        expect("travelling is answered", [&] {
            answer = who.take_travel_answer();
            return answer.has_value();
        });
        if (answer && answer->result() != packets::TravelResult::Granted) {
            story_.complain("cannot stand in the city, for reason " +
                                std::to_string(static_cast<int>(answer->result())));
        }
    }

    /// Walks east for 20 m, 12 of them outside.
    void expect_border(Client& who, const std::string& what, bool gets_in) {
        const auto step = [&](float metres) {
            const auto& here = who.own()->position();
            const auto place = moved_by(here, {metres, 0.0F, 0.0F});
            const auto ground = who.land().height_at(place);
            const auto climb =
                ground ? standing_height(*ground, who.land().water_at(place)) - here.local().y()
                       : 0.0F;
            who.move_by({metres, climb, 0.0F}, 1.0F / 30.0F, ++clock_ms_);
            return story_.let_time_pass();
        };
        for (float way = 0.0F; way < 20.0F; way += kStepMetres) {
            static_cast<void>(step(kStepMetres));
        }
        // Someone who stands still says so too, and then learns where they really are.
        for (auto waited = std::chrono::milliseconds{}; waited < std::chrono::seconds{2};) {
            waited += step(0.0F);
        }
        const auto tile = land::Tile::containing(who.own()->position());
        if ((tile.x >= kClosed.x) != gets_in) {
            story_.complain(what + ": it ended in column " + std::to_string(tile.x));
        }
    }

    template <typename Condition>
    void expect(const std::string& what, Condition&& holds) {
        story_.expect(what, holds);
    }

    Client& ann_;
    Client& bob_;
    Scene scene_;
    Storyteller<Transport> story_;
    std::uint32_t clock_ms_ = 0;
};

}  // namespace vw::bot
