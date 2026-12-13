#include <VWNexusNet/Keeper/GroupKeeper.hpp>

#include <VWNexusNet/Keeper/KeeperLicence.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

/// As many as the desk has places, so an honest desk never meets this limit.
constexpr auto kMost = CodePlaces::Limits{}.places;
constexpr CodePlaces::Limits kPlayerCodes{
    .places = kMost, .places_of_each = kMost, .crowded = kMost};
/// The next place waits until the last one is used, and counts, or is worth nothing.
constexpr CodePlaces::Limits kWorldPlaces{.places = 1, .places_of_each = 1, .crowded = 1};
constexpr std::chrono::seconds kBetweenLooks{1};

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
      owner_(client, PublicKey{owner.public_key()}, options_.group, options_.founder),
      player_codes_(kPlayerCodes),
      world_places_(kWorldPlaces),
      worlds_(options_.register_file, options_.worlds),
      machines_(client, PublicKey{owner.public_key()},
                options_.founder.value_or(PublicKey{owner.public_key()}), owner_.group(),
                options_.machines) {}

std::string GroupKeeper::answer(const KeeperRequest& request) {
    const PublicKey key{request.key};
    switch (request.wish) {
        case KeeperRequest::Wish::PlayerCode:
            return within(player_codes_, [this] { return owner_.invite_player(); });
        case KeeperRequest::Wish::WorldPlace:
            return within(world_places_, [&] { return place_world(key); });
        case KeeperRequest::Wish::DeskCertificate:
            return sign(key, OwnerCertificate::Purpose::Desk);
        case KeeperRequest::Wish::WorldCertificate:
            return certify_world(key);
        case KeeperRequest::Wish::HelperPlace:
            return is_banned(key) ? "" : machines_.place_helper(key).value_or("");
        case KeeperRequest::Wish::SparePlace:
            return is_banned(key) ? "" : machines_.place_spare(key).value_or("");
        case KeeperRequest::Wish::SpareCertificate: return certify_spare(key);
    }
    return {};
}

bool GroupKeeper::is_banned(const PublicKey& device) const {
    return BanList::read(options_.bans).has(device);
}

std::optional<std::string> GroupKeeper::place_world(const PublicKey& device) {
    return !is_banned(device) && worlds_.enter(device) ? owner_.invite_world() : std::nullopt;
}

// A server that is in its place enters the register here if the register was lost.
std::string GroupKeeper::certify_world(const PublicKey& device) {
    const auto now = std::chrono::steady_clock::now();
    if (now < next_look_ || is_banned(device)) {
        return {};
    }
    next_look_ = now + kBetweenLooks;
    const auto census = owner_.count();
    const auto is_placed = census && std::ranges::any_of(census->placed, [&](const auto& other) {
        return other.key == device && !other.may_connect;
    });
    return is_placed && worlds_.enter(device)
               ? sign(device, OwnerCertificate::Purpose::World)
               : std::string{};
}

// Only the first keeper can do this: apps do not take a keeper from a spare.
std::string GroupKeeper::certify_spare(const PublicKey& machine) const {
    return !options_.founder && !is_banned(machine) && machines_.is_spare(machine)
               ? sign(machine, OwnerCertificate::Purpose::Keeper)
               : std::string{};
}

std::string GroupKeeper::sign(const PublicKey& key, OwnerCertificate::Purpose purpose) const {
    const auto now = std::chrono::system_clock::now();
    const auto licence =
        options_.founder
            ? KeeperLicence{options_.licence, *options_.founder, PublicKey{identity_.public_key()}}
                  .read(now)
            : std::string{};
    const auto certificate = OwnerCertificate::make(identity_, key, purpose, now);
    return certificate.empty() ? certificate : certificate + licence;
}

GroupKeeper::Round GroupKeeper::put_out() {
    const auto bans = BanList::read(options_.bans);
    const auto census = owner_.count();
    if (!census) {
        throw std::runtime_error("the network does not say who is in the group");
    }
    Round round;
    round.players = census->players;
    auto removal = owner_.remove(bans);
    round.banned = std::move(removal.done);
    round.failed = std::move(removal.failed);
    worlds_.strike(bans);
    for (const auto& device : census->placed) {
        if (worlds_.has(device.key) || bans.has(device.key)) {
            continue;
        }
        if (!device.may_connect && !worlds_.is_full()) {
            round.unknown.insert(device.key);
        } else {
            (owner_.remove(device) ? round.strangers : round.failed).insert(device.key);
        }
    }
    return round;
}

}  // namespace vw::nexus
