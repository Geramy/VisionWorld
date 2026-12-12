#pragma once

#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Core/Outcome.hpp>
#include <VWLand/Office/LandBooks.hpp>
#include <VWShared/Land/LandAccess.hpp>

namespace vw::server {

/// Reads who may do what on land, for those who may change it.
class AccessReader {
public:
    /// Both must outlive this.
    AccessReader(const land::LandBooks& books, const land::PermissionResolver& permissions)
        : books_(books), permissions_(permissions) {}

    /// What holds now, so without what has ended.
    [[nodiscard]] land::Outcome<land::LandAccess> read(PersonId by, AreaId area,
                                                       land::Time now) const;

private:
    const land::LandBooks& books_;
    const land::PermissionResolver& permissions_;
};

}  // namespace vw::server
