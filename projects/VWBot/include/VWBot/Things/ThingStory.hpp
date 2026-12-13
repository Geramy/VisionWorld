#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// What two people build in the city of the LandStory, after that was told: Ann on her own
/// land, Bob on the closed parcel where she lets him. Each sees what the other does. Anyone
/// can look later whether it is all still there.
template <typename Transport>
class ThingStory {
public:
    using Client = client::WorldClient<Transport>;

    ThingStory(Client& ann, Client& bob, const land::CityPlace& city,
               typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), city_(city), story_(std::move(let_time_pass)) {}

    /// Returns what went wrong.
    [[nodiscard]] std::vector<std::string> build() {
        go_there();
        const auto tower = place(ann_, kTower, at(kAnns, 2.0F), "Ann builds");
        expect_seen("Bob sees what Ann builds", bob_, kTower, at(kAnns, 2.0F));
        const auto built = place(ann_, kStep, at(kAnns, 5.0F), "Ann builds another");
        const auto turned = turned_at(kMoved);
        story_.ask(ann_, things::ThingRequest{things::ChangeThing{ThingId{tower}, kTower, turned}},
                   "Ann moves and turns it");
        expect_seen("Bob sees it move", bob_, kTower, turned);
        story_.ask(ann_, things::ThingRequest{things::RemoveThing{ThingId{built}}},
                   "Ann takes one away");
        story_.expect("Bob sees that it is gone", [&] {
            return bob_.known().things.find(ThingId{built}) == nullptr;
        });

        place(bob_, kStep, at(kBobs, 0.5F), "Bob builds where he may");
        expect_seen("Ann sees what Bob builds", ann_, kStep, at(kBobs, 0.5F));
        refuse(bob_, things::PlaceThing{city_, kStep, at(kAnns, 0.5F)},
               land::Refusal::NotAllowedHere, "Bob builds where he may not");
        refuse(bob_, things::RemoveThing{ThingId{tower}}, land::Refusal::NotYours,
               "Bob takes away what is not his");
        return story_.take_problems();
    }

    /// Returns what is not as `build` left it.
    [[nodiscard]] std::vector<std::string> verify() {
        go_there();
        for (auto* who : {&ann_, &bob_}) {
            expect_seen("Ann's thing stands where she left it", *who, kTower, turned_at(kMoved));
            expect_seen("Bob's thing stands where he left it", *who, kStep, at(kBobs, 0.5F));
        }
        return story_.take_problems();
    }

private:
    /// Metres from the corner of the city.
    struct Spot {
        float x;
        float z;
    };
    /// See LandStory for the land: the closed parcel begins at x = 256.
    static constexpr Spot kEntrance{236.0F, 400.0F};
    static constexpr Spot kAnns{230.0F, 410.0F};
    static constexpr Spot kMoved{240.0F, 380.0F};
    static constexpr Spot kBobs{262.0F, 410.0F};

    static constexpr things::ThingForm kTower{.shape = things::Shape::Cylinder,
                                              .material = things::Material::Wood,
                                              .color = 0x20'40'60,
                                              .size = {1'000, 4'000, 1'000}};
    static constexpr things::ThingForm kStep{.shape = things::Shape::Ramp};

    void go_there() {
        for (auto* who : {&ann_, &bob_}) {
            story_.travel(*who, {city_.x, city_.z, wire::Vec3{kEntrance.x, 0.0F, kEntrance.z}});
        }
        for (const auto& spot : {kAnns, kMoved, kBobs}) {
            story_.expect("there is ground to build on",
                          [&] { return ann_.land().height_at(above(spot)).has_value(); });
        }
    }

    [[nodiscard]] wire::WorldPosition above(const Spot& spot) const {
        return {city_.x, city_.z, wire::Vec3{spot.x, 0.0F, spot.z}};
    }
    /// With its middle so far above the ground.
    [[nodiscard]] things::ThingPose at(const Spot& spot, float metres_up) const {
        const auto height = ann_.land().height_at(above(spot)).value_or(0.0F) + metres_up;
        const wire::WorldPosition place{city_.x, city_.z, wire::Vec3{spot.x, height, spot.z}};
        return {.place = things::ThingPlace::at(things::CityFrame{city_}.local(place))};
    }
    [[nodiscard]] things::ThingPose turned_at(const Spot& spot) const {
        auto pose = at(spot, 2.0F);
        pose.turn = things::ThingTurn::about_up(1.0F);
        return pose;
    }

    std::uint64_t place(Client& who, const things::ThingForm& form, const things::ThingPose& pose,
                        const std::string& what) {
        return story_.ask(who, things::ThingRequest{things::PlaceThing{city_, form, pose}}, what);
    }

    void refuse(Client& who, const things::ThingRequest& deed, land::Refusal why,
                const std::string& what) {
        const auto answer = story_.answer_to(who, deed, what);
        if (answer && answer->refusal() != why) {
            story_.complain("not refused as it should be: " + what);
        }
    }

    void expect_seen(const std::string& what, const Client& who, const things::ThingForm& form,
                     const things::ThingPose& pose) {
        story_.expect(what, [&] {
            for (const auto& [square, things] : who.known().things.squares()) {
                for (const auto& thing : *things) {
                    if (thing.form == form && thing.pose == pose) {
                        return true;
                    }
                }
            }
            return false;
        });
    }

    Client& ann_;
    Client& bob_;
    land::CityPlace city_;
    Storyteller<Transport> story_;
};

}  // namespace vw::bot
