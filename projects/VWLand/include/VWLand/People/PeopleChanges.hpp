#pragma once

#include <VWLand/Core/Changes.hpp>
#include <VWLand/People/Block.hpp>
#include <VWLand/People/Device.hpp>
#include <VWLand/People/Friendship.hpp>
#include <VWLand/People/Group.hpp>
#include <VWLand/People/Identity.hpp>
#include <VWLand/People/Person.hpp>

namespace vw::land {

struct PeopleChanges {
    Changes<Person> people;
    Changes<Identity> identities;
    Changes<Device> devices;
    Changes<Friendship> friendships;
    Changes<Block> blocks;
    Changes<Group> groups;
};

}  // namespace vw::land
