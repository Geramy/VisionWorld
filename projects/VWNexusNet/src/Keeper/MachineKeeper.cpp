#include <VWNexusNet/Keeper/MachineKeeper.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

bool is_admin(const MachineGroup::Permissions& permissions) {
    return std::ranges::find(permissions, "admin") != permissions.end();
}

bool are_same(MachineGroup::Permissions one, MachineGroup::Permissions other) {
    std::ranges::sort(one);
    std::ranges::sort(other);
    return one == other;
}

std::filesystem::path memory_beside(std::filesystem::path list) {
    return list.empty() ? list : list.replace_extension("group");
}

/// Once there are machines, a list that is missing is a mistake and not an empty one.
MachineList read_for(MachineGroup& group, const std::filesystem::path& file) {
    if (group.exists() && !std::filesystem::exists(file)) {
        throw std::runtime_error("there is no " + file.string());
    }
    return MachineList::read(file);
}

std::string about(const PublicKey& key, const std::string& what, bool is_done) {
    return key.fingerprint() + (is_done ? ": " : ": WARNING, the network refuses: ") + what;
}

}  // namespace

MachineKeeper::MachineKeeper(const NexusClient& client, const PublicKey& identity,
                             const PublicKey& founder, std::string players, Files files)
    : client_(client),
      identity_(identity),
      founder_(founder),
      players_(std::move(players)),
      files_(std::move(files)),
      helpers_(client, players_, MachineGroup::kWorldServers, memory_beside(files_.helpers)),
      spares_(client, players_, MachineGroup::kKeepers, memory_beside(files_.spares)) {}

std::optional<std::string> MachineKeeper::place_helper(const PublicKey& machine) {
    const std::scoped_lock lock{mutex_};
    return MachineList::read(files_.helpers).has(machine) ? helpers_.invite(founder_)
                                                          : std::nullopt;
}

std::optional<std::string> MachineKeeper::place_spare(const PublicKey& machine) {
    const std::scoped_lock lock{mutex_};
    return MachineList::read(files_.spares).has(machine) ? spares_.invite(founder_)
                                                         : std::nullopt;
}

std::set<std::string> MachineKeeper::put_in_order(const std::set<PublicKey>& worlds,
                                                  const BanList& bans) {
    const std::scoped_lock lock{mutex_};
    Said said;
    const auto alone = [&](const auto& look) {
        try {
            look();
        } catch (const std::runtime_error& error) {
            said.insert(error.what());
        }
    };
    alone([&] {
        const auto players = MachineGroup::entries_of(*client_, players_);
        alone([&] { look_after_helpers(worlds, bans, players, said); });
        alone([&] { look_after_spares(bans, players, said); });
    });
    return said;
}

MachineKeeper::Machines MachineKeeper::in_place(MachineGroup& group, Machines machines,
                                                const MachineList& list, const BanList& bans,
                                                Said& said) {
    std::erase_if(machines, [&](const auto& machine) {
        if (bans.has(machine.key)) {
            said.insert(about(machine.key, "is banned and was put out", group.remove(machine)));
            return true;
        }
        if (!list.has(machine.key)) {
            said.insert(about(machine.key, "is among the machines, but not on the list", true));
            return true;
        }
        return false;
    });
    return machines;
}

void MachineKeeper::look_after_helpers(const std::set<PublicKey>& worlds, const BanList& bans,
                                       const Entries& players, Said& said) {
    const auto list = read_for(helpers_, files_.helpers);
    if (!helpers_.exists()) {
        return;
    }
    const auto machines = helpers_.machines();
    std::set<PublicKey> allowed;
    for (const auto& machine : in_place(helpers_, machines, list, bans, said)) {
        if (machine.is_tier3) {
            allowed.insert(machine.key);
        } else {
            said.insert(about(machine.key,
                              "joined as Tier 4. It has to leave and join anew as Tier 3", true));
        }
    }
    const auto entries = helpers_.entries();
    const auto set = [&](const PublicKey& key, const MachineGroup::Permissions& wanted,
                         const char* what) {
        const auto entry = std::ranges::find(entries, key, &MachineGroup::Entry::key);
        if (entry == entries.end() ? wanted.empty() : are_same(entry->permissions, wanted)) {
            return;
        }
        said.insert(about(key, what, helpers_.assign(key, wanted)));
    };
    for (const auto& key : allowed) {
        set(key, MachineGroup::kAdmin, "may run a part of the world: Tier 3 and admin");
    }
    for (const auto& key : worlds) {
        set(key, MachineGroup::kColleague, "reaches the helpers");
    }
    for (const auto& entry : entries) {
        if (!allowed.contains(entry.key) && !worlds.contains(entry.key) &&
            entry.key != identity_) {
            set(entry.key, {}, "has no right among the world servers any more");
        }
    }
    show_players_to(allowed, machines, players, said);
}

// A world server keeps no tunnel to a device without any right in the players' group.
void MachineKeeper::show_players_to(const std::set<PublicKey>& allowed, const Machines& machines,
                                    const Entries& players, Said& said) {
    for (const auto& machine : machines) {
        const auto may = allowed.contains(machine.key);
        if (may == (std::ranges::find(players, machine.key, &MachineGroup::Entry::key) !=
                    players.end())) {
            continue;
        }
        const auto rights = may ? MachineGroup::kLook : MachineGroup::Permissions{};
        said.insert(about(machine.key, may ? "sees the players' group" : "sees it no more",
                          MachineGroup::assign_in(*client_, players_, machine.key, rights)));
    }
}

// Whoever is an admin of the players' group without being on the list loses that. It
// takes an admin to make one, so this is for the day that one was in the wrong hands.
void MachineKeeper::look_after_spares(const BanList& bans, const Entries& players, Said& said) {
    const auto list = read_for(spares_, files_.spares);
    std::set<PublicKey> allowed;
    for (const auto& machine : in_place(spares_, spares_.machines(), list, bans, said)) {
        allowed.insert(machine.key);
    }
    for (const auto& entry : players) {
        if (entry.key == identity_) {
            continue;
        }
        if (allowed.erase(entry.key) == 0) {
            if (is_admin(entry.permissions)) {
                said.insert(about(entry.key, "is no admin of the players any more",
                                  MachineGroup::assign_in(*client_, players_, entry.key, {})));
            }
        } else if (!is_admin(entry.permissions)) {
            allowed.insert(entry.key);
        }
    }
    for (const auto& key : allowed) {
        said.insert(about(key, "is a spare keeper: admin of the players",
                          MachineGroup::assign_in(*client_, players_, key,
                                                  MachineGroup::kAdmin)));
    }
}

}  // namespace vw::nexus
