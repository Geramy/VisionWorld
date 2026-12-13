#pragma once

#include <VWClientCore/World/WorldClient.hpp>

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// What every story needs: bots ask the server for things, time passes, and what does not
/// come true is written down.
template <typename Transport>
class Storyteller {
public:
    using Client = client::WorldClient<Transport>;
    /// Takes a short step in the world, and returns how long it was.
    using LetTimePass = std::function<std::chrono::milliseconds()>;

    explicit Storyteller(LetTimePass let_time_pass) : let_time_pass_(std::move(let_time_pass)) {}

    std::chrono::milliseconds let_time_pass() { return let_time_pass_(); }

    void pause(std::chrono::milliseconds length) {
        while (length > std::chrono::milliseconds{}) {
            length -= let_time_pass();
        }
    }

    /// Waits until `holds()`, but not for ever.
    template <typename Condition>
    void expect(const std::string& what, Condition&& holds) {
        for (auto waited = std::chrono::milliseconds{}; !holds();) {
            if (waited > kPatience) {
                complain("not so: " + what);
                return;
            }
            waited += let_time_pass();
        }
    }

    /// Returns the id of what was made, if anything.
    template <typename Deed>
    std::uint64_t ask(Client& who, const Deed& deed, const std::string& what) {
        const auto answer = answer_to(who, deed, what);
        if (answer && answer->refusal()) {
            complain(what + " was refused for reason " +
                     std::to_string(static_cast<int>(*answer->refusal())));
        }
        return answer ? answer->made() : 0;
    }

    /// Empty when the server says nothing, which is written down.
    template <typename Deed>
    std::optional<packets::VWLandAnswerPacket> answer_to(Client& who, const Deed& deed,
                                                         const std::string& what) {
        const auto request = who.ask(deed);
        std::optional<packets::VWLandAnswerPacket> answer;
        expect(what + " is answered", [&] {
            for (const auto& one : who.known().land.take_answers()) {
                if (one.request() == request) {
                    answer = one;
                }
            }
            return answer.has_value();
        });
        return answer;
    }

    void travel(Client& who, const wire::WorldPosition& place) {
        who.travel_to(place);
        std::optional<packets::VWTravelAnswerPacket> answer;
        expect("travelling is answered", [&] {
            answer = who.take_travel_answer();
            return answer.has_value();
        });
        if (answer && answer->result() != packets::TravelResult::Granted) {
            complain("cannot stand in the city, for reason " +
                     std::to_string(static_cast<int>(answer->result())));
        }
    }

    void complain(const std::string& problem) { problems_.push_back(problem); }
    /// What went wrong since the last call.
    [[nodiscard]] std::vector<std::string> take_problems() {
        return std::exchange(problems_, {});
    }

    /// Empty for a guest.
    [[nodiscard]] static PersonId person_of(const Client& client) {
        return client.known_land().person_of(client.player()).value_or(PersonId{});
    }

private:
    /// The answer to a request comes once it is stored, which takes long on a busy disk.
    static constexpr std::chrono::seconds kPatience{60};

    LetTimePass let_time_pass_;
    std::vector<std::string> problems_;
};

}  // namespace vw::bot
