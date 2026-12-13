#pragma once

#include <VWClientCore/Look/LookLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>

#include <cstdint>
#include <set>
#include <utility>

namespace vw::client {

/// The network thread's end of a `LookLink`, for one visit. What the server remembers of
/// the player counts more than what the headset does, unless they chose anew since.
class LookErrand {
public:
    /// `link` must outlive this.
    explicit LookErrand(LookLink& link) : link_(link) { link_.set_reach(LookReach::OnlyHere); }

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        const auto& looks = client.known().looks;
        if (!client.is_joined()) {
            return;
        }
        if (!client.known_land().person_of(client.player())) {
            link_.set_reach(LookReach::Guest);
            return;
        }
        if (!looks.knows(client.player())) {
            return;
        }
        hear_answer(client);
        meet(looks.of(client.player()));
        const auto wish = link_.wish();
        if (wish && wish->number != asked_wish_) {
            asked_wish_ = wish->number;
            // Painted skins do not leave the device yet.
            auto shown = *wish->look;
            shown.set_painted_skin({});
            request_ = {client.ask(avatar::WearLook{std::move(shown)})};
        }
    }

private:
    void hear_answer(auto& client) {
        for (const auto& answer : client.known().land.take_answers_to(request_)) {
            link_.settle(asked_wish_, answer.refusal() ? LookReach::Refused : LookReach::Everyone);
            request_.clear();
        }
    }

    void meet(const LookLink::Look& look) {
        if (has_met_ && look == met_) {
            return;
        }
        // Chosen before the server kept looks, or as a guest.
        if (!has_met_ && look == nullptr && !link_.wish() && link_.own() != nullptr) {
            link_.save(link_.own());
        }
        has_met_ = true;
        met_ = look;
        link_.hear(look);
    }

    LookLink& link_;
    bool has_met_ = false;
    /// How the server said last that the player looks.
    LookLink::Look met_;
    std::uint32_t asked_wish_ = 0;
    /// The one that waits for its answer, if any.
    std::set<std::uint32_t> request_;
};

}  // namespace vw::client
