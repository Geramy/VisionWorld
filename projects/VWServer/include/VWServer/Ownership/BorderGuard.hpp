#pragma once

#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Areas/LandArea.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/ActionSet.hpp>
#include <VWShared/Land/Term.hpp>

#include <optional>

namespace vw::server {

/// Decides where one person may be, as land is now.
class BorderGuard {
public:
    BorderGuard(const land::PermissionResolver& permissions, PersonId person, land::Time now)
        : permissions_(permissions), person_(person), now_(now) {}

    /// The land that does not let the person in, if there is any. Takes height into
    /// account, as the sky is open to everyone.
    [[nodiscard]] std::optional<AreaId> closed_at(const wire::WorldPosition& place,
                                                  float above_ground_metres) const;

    /// What the person may do on an area.
    [[nodiscard]] land::ActionSet rights_on(const land::LandArea& area) const;

    /// The middle of the nearest open tile, looking in eight directions.
    [[nodiscard]] std::optional<wire::WorldPosition> way_out(const wire::WorldPosition& from) const;

private:
    const land::PermissionResolver& permissions_;
    PersonId person_;
    land::Time now_;
};

}  // namespace vw::server
