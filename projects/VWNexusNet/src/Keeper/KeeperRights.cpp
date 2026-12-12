#include <VWNexusNet/Keeper/KeeperRights.hpp>

#include <pwd.h>

#include <stdexcept>

namespace vw::nexus {
namespace {

/// Only for the start of a program, before it has threads.
uid_t user_called(const std::string& name) {
    const auto* const user = ::getpwnam(name.c_str());
    if (user == nullptr) {
        throw std::invalid_argument("this machine has no user \"" + name + "\"");
    }
    return user->pw_uid;
}

}  // namespace

KeeperRights KeeperRights::of(const std::string& desk_user, const std::string& world_user) {
    return {user_called(desk_user), user_called(world_user)};
}

}  // namespace vw::nexus
