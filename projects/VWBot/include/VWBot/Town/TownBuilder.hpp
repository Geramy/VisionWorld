#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWBot/Town/TownChanges.hpp>
#include <VWBot/Town/TownPlan.hpp>
#include <VWBot/Town/TownSite.hpp>
#include <VWShared/Land/LandRequest.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <deque>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace vw::bot {

/// Builds the town as a player would, thing by thing, and takes it away again. Both look first at
/// what stands there. So what was interrupted goes on, a changed plan changes only that, and
/// doing it twice does nothing. The city belongs to whoever builds, and holds nothing but the town.
template <typename Transport>
class TownBuilder {
public:
    using Client = client::WorldClient<Transport>;

    struct Done {
        std::size_t placed = 0;
        std::size_t removed = 0;
        /// All of the town that stands now.
        std::size_t standing = 0;
        /// What went wrong. Empty when all is as it should be.
        std::vector<std::string> problems;
    };

    /// How many things to ask for in a row, and then in each second.
    struct Pace {
        double in_a_row = 50.0;
        double each_second = 4.9;
    };
    /// The server takes 60 and then five. A little less never has to be asked for again.
    static constexpr Pace kAllowed{};

    /// `builder` has joined, and is nobody's guest but a person with a name of their own.
    TownBuilder(Client& builder, typename Storyteller<Transport>::LetTimePass let_time_pass, Pace pace = kAllowed)
        : builder_(builder), story_(std::move(let_time_pass)), pace_(pace) {}

    [[nodiscard]] Done build() {
        Done done;
        if (const auto city = enter_city(); city && claim(*city) && go_there(*city)) {
            const auto plan = TownPlan::make([&, frame = things::CityFrame{*city}](float x, float z) {
                const auto above = frame.on_ground(x, z);
                return frame.local(at_height(above, builder_.land().height_at(above).value_or(0.0F))).y;
            });
            become(*city, plan, done);
        }
        done.problems = story_.take_problems();
        return done;
    }

    /// `lets_go` also gives the city up, so that others can have it.
    [[nodiscard]] Done remove(bool lets_go) {
        Done done;
        const auto city = enter_city();
        const auto own = city ? own_city(*city) : std::nullopt;
        if (own && go_there(*city)) {
            become(*city, {}, done);
            if (lets_go && standing(*city).empty()) {
                const auto first = story_.answer_to(builder_, land::LandRequest{land::LetGo{*own}}, "Letting go");
                if (first && first->refusal() == land::Refusal::AskedOnce) {
                    pause(kSecondThoughts);
                    story_.ask(builder_, land::LandRequest{land::LetGo{*own}}, "Letting go for good");
                    story_.expect("the city is free", [&] { return !own_city(*city); });
                }
            }
        }
        done.problems = story_.take_problems();
        return done;
    }

    /// Empty before anything was built.
    [[nodiscard]] const std::optional<land::CityPlace>& city() const { return city_; }

private:
    static constexpr const char* kName = "Lantern Shore";
    static constexpr std::size_t kMostWaiting = 50;
    static constexpr std::chrono::seconds kPatience{60};
    static constexpr int kMostRounds = 4;
    static constexpr std::chrono::milliseconds kSecondThoughts{5'000};
    static constexpr std::chrono::milliseconds kBetweenTravels{5'000};

    std::optional<land::CityPlace> enter_city() {
        // What the player owns comes before what they may do.
        story_.expect("the own land is known", [&] { return builder_.known_land().rights().has_value(); });
        city_ = TownSite::find(story_, builder_);
        return city_;
    }

    [[nodiscard]] std::optional<AreaId> own_city(const land::CityPlace& city) const {
        const auto& own = builder_.known_land().own_land();
        const auto found = std::ranges::find(*own, city, &land::OwnArea::place);
        return found == own->end() ? std::nullopt : std::optional{found->city};
    }

    bool claim(const land::CityPlace& city) {
        if (!own_city(city)) {
            story_.ask(builder_, land::LandRequest{land::ClaimCity{city, kName}}, "Claiming the city");
            story_.expect("the city is the builder's", [&] { return own_city(city).has_value(); });
        }
        return own_city(city).has_value();
    }

    /// To the middle of the town, from where all of it is near enough to see and to build.
    bool go_there(const land::CityPlace& city) {
        const things::CityFrame frame{city};
        constexpr auto kField = TownPlan::kGround;
        // Whoever just travelled has to wait a little before the next time.
        pause(kBetweenTravels);
        story_.travel(builder_, frame.on_ground((kField.low_x + kField.high_x) / 2.0F,
                                                (kField.low_z + kField.high_z) / 2.0F - 10.0F));
        bool is_known = false;
        story_.expect("the ground of the town is there", [&] {
            is_known = true;
            for (auto x = kField.low_x; x <= kField.high_x; x += 16.0F) {
                for (auto z = kField.low_z; z <= kField.high_z; z += 16.0F) {
                    is_known = is_known && builder_.land().height_at(frame.on_ground(x, z)).has_value();
                }
            }
            return is_known;
        });
        wait_for_things();
        return is_known;
    }

    void pause(std::chrono::milliseconds length) {
        while (length > std::chrono::milliseconds{}) {
            length -= story_.let_time_pass();
        }
    }

    /// Things come after the land. Nobody says which one is the last.
    void wait_for_things() {
        constexpr std::chrono::milliseconds kQuiet{3'000};
        auto known = builder_.known().things.change_count();
        for (auto quiet = std::chrono::milliseconds{}; quiet < kQuiet;) {
            quiet += story_.let_time_pass();
            if (const auto now = builder_.known().things.change_count(); now != known) {
                known = now;
                quiet = {};
            }
        }
    }

    [[nodiscard]] std::vector<things::Thing> standing(const land::CityPlace& city) const {
        const auto self = Storyteller<Transport>::person_of(builder_);
        std::vector<things::Thing> found;
        for (const auto& [square, things] : builder_.known().things.squares()) {
            if (square.city == city) {
                std::ranges::copy_if(*things, std::back_inserter(found),
                                     [&](const things::Thing& thing) { return thing.owner == self; });
            }
        }
        return found;
    }

    void become(const land::CityPlace& city, const TownPieces& plan, Done& done) {
        for (int round = 0; round < kMostRounds; ++round) {
            const auto changes = TownChanges::between(plan, standing(city));
            done.standing = changes.right;
            if (changes.missing.empty() && changes.extra.empty()) {
                return;
            }
            std::deque<things::ThingRequest> wishes;
            for (const auto id : changes.extra) {
                wishes.emplace_back(things::RemoveThing{id});
            }
            for (const auto& piece : changes.missing) {
                wishes.emplace_back(things::PlaceThing{city, piece.form, piece.pose});
            }
            if (!ask_for_all(std::move(wishes), done)) {
                return;
            }
            wait_for_things();
        }
        story_.complain("the town does not become what it should be");
    }

    /// False when the server said no to something, or nothing at all.
    bool ask_for_all(std::deque<things::ThingRequest> wishes, Done& done) {
        std::map<std::uint32_t, things::ThingRequest> waiting;
        auto allowed = pace_.in_a_row;
        for (auto silence = std::chrono::milliseconds{}; !wishes.empty() || !waiting.empty();) {
            while (!wishes.empty() && allowed >= 1.0 && waiting.size() < kMostWaiting) {
                waiting.emplace(builder_.ask(wishes.front()), wishes.front());
                wishes.pop_front();
                allowed -= 1.0;
            }
            const auto passed = story_.let_time_pass();
            allowed = std::min(pace_.in_a_row, allowed + pace_.each_second * std::chrono::duration<double>(passed).count());
            silence += passed;
            for (const auto& answer : builder_.known().land.take_answers()) {
                auto asked = waiting.extract(answer.request());
                if (asked.empty()) {
                    continue;
                }
                silence = {};
                const auto refusal = answer.refusal();
                if (refusal == land::Refusal::TooOften || refusal == land::Refusal::Busy) {
                    wishes.push_back(std::move(asked.mapped()));
                    allowed = std::min(allowed, 0.0);
                } else if (refusal) {
                    story_.complain("a thing was refused for reason " + std::to_string(static_cast<int>(*refusal)));
                    return false;
                } else {
                    ++(std::holds_alternative<things::PlaceThing>(asked.mapped()) ? done.placed : done.removed);
                }
            }
            if (silence > kPatience) {
                story_.complain("the server does not answer");
                return false;
            }
        }
        return true;
    }

    Client& builder_;
    Storyteller<Transport> story_;
    Pace pace_;
    std::optional<land::CityPlace> city_;
};

}  // namespace vw::bot
