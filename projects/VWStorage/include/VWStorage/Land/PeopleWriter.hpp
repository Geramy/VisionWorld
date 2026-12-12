#pragma once

#include <VWLand/People/PeopleChanges.hpp>
#include <VWStorage/Land/RowVersions.hpp>
#include <VWStorage/Land/VersionedRows.hpp>

namespace vw::storage {

/// Writes what changed about people, their devices, friends and groups, inside the
/// caller's transaction.
class PeopleWriter {
public:
    PeopleWriter(Connection& connection, RowVersions& versions)
        : connection_(connection), rows_(connection), versions_(versions) {}

    void write(const land::PeopleChanges& changes);

private:
    void write(const land::Person& person);
    void write(const land::Changes<land::Identity>& identities);
    void write(const land::Changes<land::Device>& devices);
    void write(const land::Friendship& friendship);
    void write(const land::Changes<land::Block>& blocks);
    void write(const land::Group& group);
    void write_members(const land::Group& group);

    Connection& connection_;
    VersionedRows rows_;
    RowVersions& versions_;
};

}  // namespace vw::storage
