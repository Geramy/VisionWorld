#pragma once

#include <VWClientCore/Ownership/KnownLand.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/GroupRequest.hpp>
#include <VWShared/Land/LandAccess.hpp>
#include <VWShared/Land/LandFacts.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <type_traits>
#include <variant>

namespace vw::client {

/// Carries questions and requests about land to the network thread, and the answers, the
/// city plans and the player's own land back. One thread asks and takes the answers.
class LandLink {
public:
    /// A place to learn about, land to learn about who may do what there, or something to
    /// be done.
    using Wish =
        std::variant<wire::WorldPosition, AreaId, land::LandRequest, land::GroupRequest>;

    struct Facts {
        /// What `ask` returned.
        std::uint32_t number = 0;
        land::LandFacts facts;
    };
    /// Only for those who manage the land. Others get an Answer that says so.
    struct Access {
        std::uint32_t number = 0;
        land::LandAccess access;
    };
    struct Answer {
        std::uint32_t number = 0;
        /// Empty when it is done and stored.
        std::optional<land::Refusal> refusal;
        /// The id of the new city, parcel or group, or 0.
        std::uint64_t made = 0;
    };

    /// Returns the number that the answer will have. Empty when too much waits already.
    /// What is asked without a connection, or just before it breaks, gets no answer.
    std::optional<std::uint32_t> ask(Wish wish) {
        Numbered next;
        next.number = ++count_;
        next.wanted = std::move(wish);
        return wishes_.post(std::move(next)) ? std::optional{count_} : std::nullopt;
    }
    /// Each one once.
    [[nodiscard]] std::optional<Facts> take_facts() { return facts_.take(); }
    [[nodiscard]] std::optional<Access> take_access() { return access_.take(); }
    [[nodiscard]] std::optional<Answer> take_answer() { return answers_.take(); }
    /// Who owns what in a city near the player, as it is now. Null for other cities. The
    /// plan never changes; a newer one takes its place.
    [[nodiscard]] std::shared_ptr<const land::CityPlan> city_at(const land::CityPlace& place) {
        if (const auto* newest = cities_.take()) {
            known_cities_ = *newest;
        }
        const auto found = known_cities_.find(place);
        return found == known_cities_.end() ? nullptr : found->second;
    }

    /// All land of the player and their groups, in the whole world. Null when it has not
    /// changed since the last call. For one thread, which need not be the one that asks. A
    /// copy of what this points to stays readable while newer lists come.
    [[nodiscard]] const KnownLand::Areas* take_own_land() { return own_land_.take(); }

    /// Network thread: a new visit begins. Wishes from before are too old.
    void begin_visit() {
        while (wishes_.take()) {
        }
        asked_.clear();
        told_cities_ = 0;
        told_own_land_ = 0;
        cities_.publish({});
        own_land_.publish(KnownLand{}.own_land());
    }
    /// Network thread: passes on what came since the last call, both ways. `client` is the
    /// WorldClient of this visit.
    template <typename Client>
    void exchange_with(Client& client) {
        while (const auto wish = wishes_.take()) {
            const auto request =
                std::visit([&](const auto& wanted) { return client.ask(wanted); },
                           wish->wanted);
            asked_[request] = wish->number;
        }
        auto& known = client.known().land;
        if (const auto packet = known.take_facts()) {
            if (const auto number = number_of(packet->request())) {
                static_cast<void>(facts_.post({*number, packet->facts()}));
            }
        }
        if (const auto packet = known.take_access()) {
            if (const auto number = number_of(packet->request())) {
                static_cast<void>(packet->refusal()
                                      ? answers_.post({*number, packet->refusal(), 0})
                                      : access_.post({*number, packet->access()}));
            }
        }
        for (const auto& packet : known.take_answers_to(asked_)) {
            if (const auto number = number_of(packet.request())) {
                static_cast<void>(answers_.post({*number, packet.refusal(), packet.made()}));
            }
        }
        if (known.city_change_count() != told_cities_) {
            told_cities_ = known.city_change_count();
            cities_.publish(known.cities());
        }
        if (known.own_land_change_count() != told_own_land_) {
            told_own_land_ = known.own_land_change_count();
            own_land_.publish(known.own_land());
        }
    }

private:
    struct Numbered {
        std::uint32_t number = 0;
        Wish wanted;
    };

    [[nodiscard]] std::optional<std::uint32_t> number_of(std::uint32_t request) {
        const auto found = asked_.extract(request);
        return found ? std::optional{found.mapped()} : std::nullopt;
    }

    Mailbox<Numbered> wishes_;
    Mailbox<Facts> facts_;
    Mailbox<Access> access_;
    Mailbox<Answer> answers_;
    LatestValue<KnownLand::Cities> cities_;
    LatestValue<KnownLand::Areas> own_land_;

    /// Only the asking thread uses these.
    std::uint32_t count_ = 0;
    KnownLand::Cities known_cities_;

    /// Only the network thread uses these: the numbers here of requests on their way.
    std::map<std::uint32_t, std::uint32_t> asked_;
    std::uint64_t told_cities_ = 0;
    std::uint64_t told_own_land_ = 0;
};

}  // namespace vw::client
