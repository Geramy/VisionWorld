#pragma once

#include <VWLand/Mail/OperatorOrder.hpp>
#include <VWLand/Office/ModelCommands.hpp>
#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/People/AdmissionRules.hpp>
#include <VWLand/Storage/ThreadedJournal.hpp>
#include <VWServer/Ownership/OwnershipRules.hpp>

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace vw::server {

/// The land office of a running world, and the thread that stores what it decides.
template <typename Store>
class LandRecords {
public:
    using Office = land::LandOffice<land::ThreadedJournal<Store>>;

    /// Throws std::runtime_error when the store does not tell what there is.
    LandRecords(std::shared_ptr<Store> store, const OwnershipRules& rules)
        : LandRecords(store, loaded(*store, rules.server), rules) {}

    [[nodiscard]] Office& office() { return office_; }
    [[nodiscard]] const Office& office() const { return office_; }
    [[nodiscard]] const land::LandBooks& books() const { return office_.books(); }

    [[nodiscard]] static land::Time real_time() {
        return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    }

    /// Someone enters, after proving who they are or not. Returns the person, nobody for
    /// a guest, or `Suspended` for someone who has to go.
    [[nodiscard]] land::Outcome<PersonId> admit(const std::optional<PersonKey>& key,
                                                const std::optional<DeviceKey>& device,
                                                const std::string& name, land::Time now) {
        if (!device) {
            return PersonId{};
        }
        if (!key) {
            const auto* known = books().people.devices().find(*device);
            return known == nullptr || is_welcome(known->person, now)
                       ? land::Outcome<PersonId>{PersonId{}}
                       : land::Refusal::Suspended;
        }
        const land::Arrival arrival{.key = *key, .device = *device, .name = name};
        if (land::AdmissionRules{books().people, now}.is_worth_noting(arrival)) {
            const auto noted = office_.operate(now, &land::OperatorCommands::admit, arrival);
            if (!noted && noted.refusal() == land::Refusal::Suspended) {
                return noted.refusal();
            }
        }
        // While too much waits to be stored, newcomers are guests.
        const auto person = office_.person_with(*key);
        if (person && !is_welcome(*person, now)) {
            return land::Refusal::Suspended;
        }
        return person.value_or(PersonId{});
    }

    /// False for someone who was suspended, and for a newcomer who could not be written
    /// down after all.
    [[nodiscard]] bool is_welcome(PersonId id, land::Time now) const {
        const auto* person = office_.person(id);
        return person != nullptr && !person->is_suspended(now);
    }

    /// For how long someone who was not admitted has to stay away.
    [[nodiscard]] land::Term suspension_of(const std::optional<PersonKey>& key,
                                           const std::optional<DeviceKey>& device) const {
        auto id = key ? office_.person_with(*key) : std::nullopt;
        if (const auto* known = device ? books().people.devices().find(*device) : nullptr;
            known != nullptr && (!id || is_welcome(*id, real_time()))) {
            id = known->person;
        }
        const auto* person = id ? office_.person(*id) : nullptr;
        return person != nullptr ? person->suspended.value_or(land::Term{}) : land::Term{};
    }

    /// True when the order is done already, or what it is about is no more. Otherwise it has
    /// to come again, as it can fail.
    [[nodiscard]] bool carries_out(const land::OperatorOrder& order) {
        return std::visit([&](const auto& one) { return carries_out(one); }, order.what);
    }

    /// Writes down what somebody brought. Returns why that is refused.
    [[nodiscard]] std::optional<land::Refusal> import_model(PersonId by, const things::ModelFacts& facts,
                                                            const land::ModelRules& rules) {
        const auto ticket =
            office_.run(land::Asker{by}, real_time(), &land::ModelCommands::add, facts, rules);
        return ticket ? std::nullopt : std::optional{ticket.refusal()};
    }
    /// Forgets those that no thing looks like.
    void forget_models(const std::vector<Sha256::Digest>& files) {
        static_cast<void>(office_.operate(real_time(), &land::OperatorCommands::forget_models, files));
    }

    /// Waits until everything is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return journal_.drain(timeout); }

private:
    [[nodiscard]] bool carries_out(const land::SuspendPerson& order) {
        const auto* person = books().people.people().find(order.person);
        if (person == nullptr || person->suspended == order.term) {
            return true;
        }
        static_cast<void>(office_.operate(real_time(), &land::OperatorCommands::suspend,
                                          order.person, order.term));
        return false;
    }
    [[nodiscard]] bool carries_out(const land::HideThings& order) {
        const auto* person = books().people.people().find(order.person);
        if (person == nullptr || person->has_hidden_things == order.is_hidden) {
            return true;
        }
        static_cast<void>(office_.operate(real_time(), &land::OperatorCommands::hide_things,
                                          order.person, order.is_hidden));
        return false;
    }
    [[nodiscard]] bool carries_out(const land::TakeThing& order) {
        if (books().things.things().find(order.thing) == nullptr) {
            return true;
        }
        static_cast<void>(office_.operate(real_time(), &land::OperatorCommands::take_thing,
                                          order.thing));
        return false;
    }

    [[nodiscard]] bool carries_out(const land::TakeModel& order) {
        const auto* model = books().models.find(order.file);
        if (model == nullptr || model->is_taken_away) {
            return true;
        }
        static_cast<void>(office_.operate(real_time(), &land::OperatorCommands::take_model,
                                          order.file));
        return false;
    }

    LandRecords(std::shared_ptr<Store> store, const land::LandChanges& stored,
                const OwnershipRules& rules)
        : store_(std::move(store)),
          journal_(*store_, rules.server),
          office_(journal_, stored, rules.server, rules.free_cities, rules.ground,
                  rules.building.limits) {}

    [[nodiscard]] static land::LandChanges loaded(Store& store, std::uint16_t server) {
        auto stored = store.load(server);
        if (!stored) {
            throw std::runtime_error{"Cannot load who owns the land"};
        }
        return std::move(*stored);
    }

    std::shared_ptr<Store> store_;
    land::ThreadedJournal<Store> journal_;
    Office office_;
};

}  // namespace vw::server
