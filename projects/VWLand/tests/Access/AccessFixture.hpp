#pragma once

#include "../People/PeopleFixture.hpp"

#include <VWLand/Access/AccessRules.hpp>
#include <VWLand/Regions/RegionRules.hpp>

#include <array>

namespace vw::land {

inline constexpr Time kNow{std::chrono::seconds{1'000'000}};
inline constexpr std::array kAllActions{Action::Enter,       Action::Build, Action::Terraform,
                                        Action::MoveObjects, Action::Copy,  Action::Transfer,
                                        Action::Manage};

/// Ann has a city with a parcel in its lowest corner, 64 m wide.
class AccessFixture : public PeopleFixture {
protected:
    using PeopleFixture::run;

    void SetUp() override {
        PeopleFixture::SetUp();
        city_ = claim(kAnn);
        parcel_ = split(kAnn, city_, TileSet::rectangle({0, 0}, 4, 4));
    }

    std::optional<Refusal> run(const Outcome<Changes<AccessList>>& outcome) {
        if (!outcome) {
            return outcome.refusal();
        }
        access_.apply(*outcome);
        return std::nullopt;
    }

    void give(AreaId area, const Subject& to, ActionSet actions, const Term& term = {}) {
        const auto& owner = std::get<PersonId>(*this->area(area).owner);
        EXPECT_EQ(run(access_rules_.give(owner, area, to, {actions, term}, kNow)), std::nullopt);
    }

    [[nodiscard]] static Request request(PersonId person, Action action, float x = 8.0F,
                                         float z = 8.0F) {
        return {person, action, kCities.place(0, 0, {x, 0.0F, z}), 0.0F, kNow};
    }

    /// On the parcel.
    [[nodiscard]] Answer ask(PersonId person, Action action) const {
        return resolver_.explain(request(person, action));
    }

    [[nodiscard]] static Answer yes(Reason reason, AreaId area) { return {true, reason, area}; }
    [[nodiscard]] static Answer no(Reason reason, AreaId area) { return {false, reason, area}; }

    AreaId city_{};
    AreaId parcel_{};
    RegionMap regions_;
    RegionRules region_rules_{map_, regions_, ids_};
    AccessBook access_;
    AccessRules access_rules_{map_, regions_, people_, access_};
    PermissionResolver resolver_{map_, regions_, people_, access_};
};

inline void PrintTo(const Answer& answer, std::ostream* out) {
    *out << (answer ? "yes, " : "no, ") << describe(answer.reason);
}

}  // namespace vw::land
