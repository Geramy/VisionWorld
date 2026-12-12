#include <VWNexusNet/Keeper/GroupKeeper.hpp>

#include <VWNexusNet/Desk/DeskCertificate.hpp>

#include <chrono>
#include <utility>

namespace vw::nexus {
namespace {

/// As many as the desk has places, so an honest desk never meets this limit.
constexpr auto kMost = CodePlaces::Limits{}.places;
constexpr CodePlaces::Limits kPlayerCodes{
    .places = kMost, .places_of_each = kMost, .crowded = kMost};
/// The next place waits until the last one is used, and counts, or is worth nothing.
constexpr CodePlaces::Limits kWorldPlaces{.places = 1, .places_of_each = 1, .crowded = 1};

template <typename Issue>
std::string within(CodePlaces& places, Issue&& issue) {
    if (places.ask({}, std::chrono::steady_clock::now()) != CodePlaces::Verdict::Yes) {
        return {};
    }
    auto issued = issue();
    if (!issued) {
        places.give_back();
    }
    return std::move(issued).value_or("");
}

}  // namespace

GroupKeeper::GroupKeeper(const NexusClient& client, const lnsdk::Identity& owner, Options options)
    : options_(std::move(options)),
      identity_(owner),
      owner_(client, PublicKey{owner.public_key()}),
      player_codes_(kPlayerCodes),
      world_places_(kWorldPlaces) {}

std::string GroupKeeper::answer(const KeeperRequest& request) {
    switch (request.wish) {
        case KeeperRequest::Wish::PlayerCode:
            return within(player_codes_, [this] { return owner_.invite_player(); });
        case KeeperRequest::Wish::WorldPlace:
            return within(world_places_, [this] { return place_world(); });
        case KeeperRequest::Wish::DeskCertificate:
            return DeskCertificate::make(identity_, PublicKey{request.key},
                                         std::chrono::system_clock::now());
    }
    return {};
}

std::optional<std::string> GroupKeeper::place_world() {
    const auto worlds = owner_.count_worlds();
    return worlds && *worlds < options_.worlds ? owner_.invite_world() : std::nullopt;
}

std::set<PublicKey> GroupKeeper::apply_bans() {
    return owner_.remove(BanList::read(options_.bans));
}

}  // namespace vw::nexus
