#pragma once

#include "TestDatabase.hpp"

#include <VWLand/Office/AreaCommands.hpp>
#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/Office/PeopleCommands.hpp>
#include <VWLand/Office/RegionCommands.hpp>
#include <VWLand/Storage/DirectJournal.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWStorage/Land/PostgresLandStore.hpp>

#include <memory>
#include <string>
#include <utility>

namespace vw::storage {

inline const land::CityGrid kCities;
inline constexpr PersonId kAnn{1};
inline constexpr PersonId kBob{2};
inline constexpr PersonId kCat{3};
inline constexpr land::Time kNow{std::chrono::seconds{1'000'000}};

/// One world server: its store, and the office that uses it.
class LandWorld {
public:
    LandWorld(const DatabaseAddress& address, std::uint16_t server)
        : store_(address, [this](const std::string& problem) { problem_ = problem; }),
          journal_(store_, server) {
        const auto stored = store_.load(server);
        EXPECT_TRUE(stored) << problem_;
        constexpr std::uint16_t kGround = 40'000;
        office_ = std::make_unique<Office>(journal_, stored.value_or(land::LandChanges{}), server,
                                           land::FreeCities{}, kGround);
    }

    LandWorld(const LandWorld&) = delete;
    LandWorld& operator=(const LandWorld&) = delete;

    void enrol_everyone() {
        for (const auto person : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(operate(&land::OperatorCommands::enrol, person));
        }
    }

    template <typename Command, typename... Given>
    land::Outcome<land::LandChanges> ask(const land::Asker& by, Command command, const Given&... given) {
        return settled(office_->run(by, kNow, command, given...));
    }

    template <typename Command, typename... Given>
    land::Outcome<land::LandChanges> operate(Command command, const Given&... given) {
        return settled(office_->operate(kNow, command, given...));
    }

    /// Returns the new city, or no id when that was refused.
    AreaId claim(const land::Asker& by, const land::CityPlace& place) {
        const auto outcome = ask(by, &land::AreaCommands::claim, place, "City");
        return outcome ? outcome->land.cities.put.front().id : AreaId{};
    }

    [[nodiscard]] const land::LandBooks& books() const { return office_->books(); }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    [[nodiscard]] PostgresLandStore& store() { return store_; }

private:
    using Journal = land::DirectJournal<PostgresLandStore>;
    using Office = land::LandOffice<Journal>;

    land::Outcome<land::LandChanges> settled(const land::Outcome<land::Ticket>& ticket) {
        if (!ticket) {
            return ticket.refusal();
        }
        return std::move(office_->settle().front().outcome);
    }

    std::string problem_;
    PostgresLandStore store_;
    Journal journal_;
    std::unique_ptr<Office> office_;
};

}  // namespace vw::storage
