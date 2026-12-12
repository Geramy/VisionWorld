#pragma once

#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/GroupRequest.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// What two people do with a city: Ann claims it, gives a parcel to Bob and one to a
/// group that he joins, and closes a third. Anyone can look later whether it is all
/// still so. Both must have entered the world and stand where they arrived.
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

    /// `let_time_pass` takes a short step in the world, and returns how long it was.
    LandStory(Client& ann, Client& bob, const Scene& scene,
              std::function<std::chrono::milliseconds()> let_time_pass)
        : ann_(ann), bob_(bob), scene_(scene), let_time_pass_(std::move(let_time_pass)) {}

    /// Returns what went wrong.
    [[nodiscard]] std::vector<std::string> build() {
        const auto bob = id_of(bob_);
        const auto city = ask(ann_, land::ClaimCity{.place = scene_.city, .name = kCity}, "claim");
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
        return std::exchange(problems_, {});
    }

    /// Returns what is not as `build` left it.
    [[nodiscard]] std::vector<std::string> verify() {
        expect("Ann has the city and the parcel of the group", [&] {
            return owns(ann_, land::Tile{.x = 40, .z = 40}) && owns(ann_, kClosed) &&
                   owns(ann_, kClubs) && !owns(ann_, kBobs);
        });
        expect("Bob has his parcel and that of the group", [&] {
            return owns(bob_, kBobs) && owns(bob_, kClubs) && !owns(bob_, kClosed);
        });
        expect("Bob is in the group", [&] {
            const auto& groups = bob_.known_land().groups();
            return groups.size() == 1 && groups.front().name == kClub &&
                   !groups.front().is_invitation;
        });
        travel(bob_, kBesideClosed);
        expect("Bob reads who owns what", [&] {
            const auto plan = bob_.known_land().city_at(scene_.city);
            return plan && plan->name == kCity && is_owner(*plan, kBobs, bob_) &&
                   is_owner(*plan, kClosed, ann_);
        });
        const auto question = bob_.ask_land(wire::WorldPosition{
            scene_.city.x, scene_.city.z, wire::Vec3{16 * 16.0F + 8.0F, 0.0F, 24 * 16.0F + 8.0F}});
        expect("Bob learns that the parcel is closed", [&] {
            const auto answer = bob_.known_land().take_facts();
            return answer && answer->request() == question &&
                   answer->facts().state == land::LandState::Closed;
        });
        expect_border(bob_, "Bob stays out of the closed parcel", false);
        expect("Bob hears why", [&] { return bob_.known_land().take_closed_land().has_value(); });
        travel(ann_, kBesideClosed);
        expect_border(ann_, "Ann enters her closed parcel", true);
        return std::exchange(problems_, {});
    }

private:
    static constexpr const char* kCity = "Story";
    static constexpr const char* kClub = "Readers";
    static constexpr std::chrono::seconds kPatience{10};

    /// The lowest corners of three parcels of 64 m. Two lie at the edge of the city, as land
    /// that nobody could reach cannot be given away.
    static constexpr std::int32_t kParcelTiles = 4;
    static constexpr land::Tile kBobs{.x = 0, .z = 16};
    static constexpr land::Tile kClubs{.x = 0, .z = 24};
    static constexpr land::Tile kClosed{.x = 16, .z = 24};
    static constexpr float kStepMetres = 0.1F;

    /// 12 m from the closed parcel, in the middle of its side.
    struct Spot {
        float x;
        float z;
    };
    static constexpr Spot kBesideClosed{16 * 16.0F - 12.0F, 24 * 16.0F + 32.0F};

    [[nodiscard]] static PersonId id_of(const Client& client) {
        return client.known_land().person_of(client.player()).value_or(PersonId{});
    }

    std::uint64_t split(std::uint64_t city, const land::Tile& corner) {
        return ask(ann_, land::SplitArea{.area = AreaId{city},
                                         .piece = land::TileSet::rectangle(corner, kParcelTiles,
                                                                           kParcelTiles)},
                   "split");
    }

    /// Returns the id of what was made, if anything.
    template <typename Deed>
    std::uint64_t ask(Client& who, const Deed& deed, const std::string& what) {
        const auto request = who.ask_land(deed);
        std::optional<packets::VWLandAnswerPacket> answer;
        expect(what + " is answered", [&] {
            for (const auto& one : who.known_land().take_answers()) {
                if (one.request() == request) {
                    answer = one;
                }
            }
            return answer.has_value();
        });
        if (answer && answer->refusal()) {
            problems_.push_back(what + " was refused for reason " +
                                std::to_string(static_cast<int>(*answer->refusal())));
        }
        return answer ? answer->made() : 0;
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
            problems_.push_back("cannot stand in the city, for reason " +
                                std::to_string(static_cast<int>(answer->result())));
        }
    }

    /// Walks east for 20 m, 12 of them outside.
    void expect_border(Client& who, const std::string& what, bool gets_in) {
        const auto step = [&](float metres) {
            who.move_by({metres, 0.0F, 0.0F}, 1.0F / 30.0F, ++clock_ms_);
            return let_time_pass_();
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
            problems_.push_back(what + ": it ended in column " + std::to_string(tile.x));
        }
    }

    template <typename Condition>
    void expect(const std::string& what, Condition&& holds) {
        for (auto waited = std::chrono::milliseconds{}; !holds();) {
            if (waited > kPatience) {
                problems_.push_back("not so: " + what);
                return;
            }
            waited += let_time_pass_();
        }
    }

    Client& ann_;
    Client& bob_;
    Scene scene_;
    std::function<std::chrono::milliseconds()> let_time_pass_;
    std::vector<std::string> problems_;
    std::uint32_t clock_ms_ = 0;
};

}  // namespace vw::bot
