#pragma once

#include <VWClientCore/Things/KnownThings.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <utility>

namespace vw::client {

/// Carries what the player does with things to the network thread, and the answers and the
/// things around them back. One thread asks and takes the answers.
class ThingsLink {
public:
    struct Answer {
        /// What `ask` returned.
        std::uint32_t number = 0;
        /// Empty when it is done and stored.
        std::optional<land::Refusal> refusal;
        /// The id of a new thing, or 0.
        ThingId made{};
    };
    struct Around {
        KnownThings::Squares squares;
        KnownThings::Owners owners;
        /// The id of the player, or 0 for a guest.
        PersonId player{};
    };

    /// Returns the number that the answer will have. Empty when too much waits already.
    std::optional<std::uint32_t> ask(const things::ThingRequest& deed) {
        return deeds_.post({++count_, deed}) ? std::optional{count_} : std::nullopt;
    }
    [[nodiscard]] std::optional<Answer> take_answer() { return answers_.take(); }
    /// Null when nothing has changed since the last call.
    [[nodiscard]] const Around* take_around() { return around_.take(); }

    /// Network thread: a new visit begins. Wishes from before are too old.
    void begin_visit() {
        while (deeds_.take()) {
        }
        asked_.clear();
        told_ = {};
        around_.publish({});
    }
    /// Network thread: passes on what came since the last call, both ways. `client` is the
    /// WorldClient of this visit.
    template <typename Client>
    void run(Client& client) {
        while (const auto wish = deeds_.take()) {
            asked_[client.ask(wish->deed)] = wish->number;
        }
        for (const auto& packet : client.known().land.take_answers_to(asked_)) {
            const auto found = asked_.extract(packet.request());
            static_cast<void>(
                answers_.post({found.mapped(), packet.refusal(), ThingId{packet.made()}}));
        }
        const auto& things = client.known().things;
        const auto player = client.known_land().person_of(client.player()).value_or(PersonId{});
        if (const std::pair now{things.change_count(), player}; now != told_) {
            told_ = now;
            around_.publish({things.squares(), things.owners(), player});
        }
    }

private:
    struct Numbered {
        std::uint32_t number = 0;
        things::ThingRequest deed;
    };

    Mailbox<Numbered> deeds_;
    Mailbox<Answer> answers_;
    LatestValue<Around> around_;

    /// Only the asking thread uses this.
    std::uint32_t count_ = 0;

    /// Only the network thread uses these: the numbers here of requests on their way.
    std::map<std::uint32_t, std::uint32_t> asked_;
    std::pair<std::uint64_t, PersonId> told_{};
};

}  // namespace vw::client
