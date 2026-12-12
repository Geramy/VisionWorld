#pragma once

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

    /// Waits until everything is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return journal_.drain(timeout); }

private:
    LandRecords(std::shared_ptr<Store> store, const land::LandChanges& stored,
                const OwnershipRules& rules)
        : store_(std::move(store)),
          journal_(*store_, rules.server),
          office_(journal_, stored, rules.server, rules.free_cities, rules.ground) {}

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
