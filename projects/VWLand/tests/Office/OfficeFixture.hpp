#pragma once

#include <VWLand/Office/AreaCommands.hpp>
#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/Office/PeopleCommands.hpp>
#include <VWLand/Office/RegionCommands.hpp>
#include <VWLand/Storage/DirectJournal.hpp>
#include <VWLand/Storage/MemoryLandStore.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <optional>

namespace vw::land {

inline const CityGrid kCities;
inline constexpr PersonId kAnn{1};
inline constexpr PersonId kBob{2};
inline constexpr PersonId kCat{3};
inline constexpr Time kNow{std::chrono::seconds{1'000'000}};

/// An office where Ann, Bob and Cat have accounts.
class OfficeFixture : public testing::Test {
protected:
    void SetUp() override {
        for (const auto person : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(operate(&OperatorCommands::enrol, person));
        }
    }

    /// Carries out a request until it is stored.
    template <typename Command, typename... Given>
    Outcome<LandChanges> ask(PersonId by, Command command, const Given&... given) {
        return settled(office_.run(by, kNow, command, given...));
    }

    template <typename Command, typename... Given>
    Outcome<LandChanges> operate(Command command, const Given&... given) {
        return settled(office_.operate(kNow, command, given...));
    }

    /// Empty when it went through.
    template <typename Command, typename... Given>
    std::optional<Refusal> run(PersonId by, Command command, const Given&... given) {
        const auto outcome = ask(by, command, given...);
        return outcome ? std::nullopt : std::optional{outcome.refusal()};
    }

    AreaId claim(PersonId by, const CityPlace& place = kCities.at(0, 0)) {
        const auto outcome = ask(by, &AreaCommands::claim, place, "City");
        EXPECT_TRUE(outcome);
        return outcome->land.cities.put.front().id;
    }

    AreaId split(PersonId by, AreaId area, const TileSet& piece) {
        const auto outcome = ask(by, &AreaCommands::split, area, piece);
        EXPECT_TRUE(outcome);
        return outcome->land.areas.put.back().id;
    }

    GroupId found_group(PersonId by) {
        const auto outcome = ask(by, &PeopleCommands::found_group, "Group");
        EXPECT_TRUE(outcome);
        return outcome->people.groups.put.front().id;
    }

    [[nodiscard]] const LandArea* area(AreaId id) const {
        return office_.books().land.areas().find(id);
    }

    [[nodiscard]] bool may(PersonId person, Action action, AreaId on) const {
        return static_cast<bool>(
            office_.permissions().explain_on(*area(on), person, action, kNow));
    }

    Outcome<LandChanges> settled(const Outcome<Ticket>& ticket) {
        if (!ticket) {
            return ticket.refusal();
        }
        auto all = office_.settle();
        EXPECT_EQ(all.size(), 1U);
        EXPECT_EQ(all.front().ticket, *ticket);
        return std::move(all.front().outcome);
    }

    MemoryLandStore store_;
    DirectJournal<MemoryLandStore> journal_{store_, 1};
    LandOffice<DirectJournal<MemoryLandStore>> office_{journal_, {}, 1};
};

}  // namespace vw::land
