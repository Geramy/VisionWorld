#pragma once

#include <VWLand/People/PeopleChanges.hpp>
#include <VWStorage/Land/RowVersions.hpp>
#include <VWStorage/Postgres/Connection.hpp>

namespace vw::storage {

/// Reads all people, their devices, friends and groups. The caller's transaction must
/// show one moment, or the tables may not fit together.
class PeopleLoader {
public:
    PeopleLoader(Connection& connection, RowVersions& versions)
        : connection_(connection), versions_(versions) {}

    void load(land::PeopleChanges& all);

private:
    void load_people(land::Changes<land::Person>& all);
    void load_identities(land::Changes<land::Identity>& all);
    void load_devices(land::Changes<land::Device>& all);
    void load_friendships(land::Changes<land::Friendship>& all);
    void load_blocks(land::Changes<land::Block>& all);
    void load_groups(land::Changes<land::Group>& all);

    Connection& connection_;
    RowVersions& versions_;
};

}  // namespace vw::storage
