#pragma once

#include <VWLand/Office/AreaCommands.hpp>
#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/Office/PeopleCommands.hpp>
#include <VWLand/Office/RegionCommands.hpp>
#include <VWLand/Storage/MemoryLandStore.hpp>

#include <gtest/gtest.h>

#include <optional>

namespace vw::land {

inline constexpr PersonId kAnn{1};
inline constexpr PersonId kBob{2};
inline constexpr PersonId kCat{3};
inline constexpr Time kNow{std::chrono::seconds{1'000'000}};

/// An office where Ann, Bob and Cat have accounts.
class OfficeFixture : public testing::Test {
protected:
    void SetUp() override {
        for (const auto person : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(office_.operate(kNow, &OperatorCommands::enrol, person));
        }
    }

    /// Empty when it went through.
    template <typename Command, typename... Given>
    std::optional<Refusal> run(PersonId by, Command command, const Given&... given) {
        const auto outcome = office_.run(by, kNow, command, given...);
        return outcome ? std::nullopt : std::optional{outcome.refusal()};
    }

    AreaId claim(PersonId by, const CityPlace& place = {}) {
        const auto outcome = office_.run(by, kNow, &AreaCommands::claim, place, "City");
        EXPECT_TRUE(outcome);
        return outcome->land.cities.put.front().id;
    }

    AreaId split(PersonId by, AreaId area, const TileSet& piece) {
        const auto outcome = office_.run(by, kNow, &AreaCommands::split, area, piece);
        EXPECT_TRUE(outcome);
        return outcome->land.areas.put.back().id;
    }

    GroupId found_group(PersonId by) {
        const auto outcome = office_.run(by, kNow, &PeopleCommands::found_group, "Group");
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

    MemoryLandStore store_;
    LandOffice<MemoryLandStore> office_{store_, {}, 1};
};

}  // namespace vw::land
