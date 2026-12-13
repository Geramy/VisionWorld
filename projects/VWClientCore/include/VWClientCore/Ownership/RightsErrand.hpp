#pragma once

#include <VWClientCore/Ownership/RightsLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>

#include <cstdint>
#include <deque>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {

/// The network thread's end of a `RightsLink`, for one visit. It must be the only one that
/// asks the server who may do what on land.
class RightsErrand {
public:
    /// `link` must outlive this. What was wanted while there was no connection would come
    /// as a surprise now, so it is forgotten.
    explicit RightsErrand(RightsLink& link) : link_(link) {
        static_cast<void>(link_.take_wishes());
        look_again();
    }

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) {
            return;
        }
        for (const auto& wish : link_.take_wishes()) {
            std::visit([&](const auto& wanted) { take(wanted); }, wish);
        }
        auto& known = client.known().land;
        if (const auto packet = known.take_access(); packet && packet->request() == asked_) {
            hear(*packet);
        }
        for (const auto& answer : known.take_answers_to(from_page_.sent)) {
            hear(answer, from_page_);
        }
        for (const auto& answer : known.take_answers_to(from_rows_.sent)) {
            hear(answer, from_rows_);
        }
        if (!asked_ && !questions_.empty()) {
            asked_ = client.ask(questions_.front().area);
        }
        for (auto* changes : {&from_page_, &from_rows_}) {
            for (const auto& right : std::exchange(changes->wanted, {})) {
                changes->sent.insert(client.ask(land::LandRequest{right}));
            }
        }
    }

private:
    struct Question {
        AreaId area{};
        /// What is to become true once the answer says how it is now.
        std::optional<Visitors> wanted;
    };
    struct Changes {
        [[nodiscard]] bool are_done() const { return wanted.empty() && sent.empty(); }

        std::vector<land::GiveRight> wanted;
        /// Without an answer yet.
        std::set<std::uint32_t> sent;
    };

    void take(AreaId area) { questions_.push_back({area, {}}); }
    void take(const RightsLink::LetIn& wish) { questions_.push_back({wish.area, wish.who}); }
    void take(const land::GiveRight& right) { from_page_.wanted.push_back(right); }

    void hear(const packets::VWLandAccessPacket& packet);
    void hear(const packets::VWLandAnswerPacket& answer, Changes& changes);
    void let_in(Visitors visitors, const land::LandAccess& access);
    void look_again();

    RightsLink& link_;
    /// The first one is on its way when `asked_` has its number.
    std::deque<Question> questions_;
    std::optional<std::uint32_t> asked_;
    Changes from_page_;
    Changes from_rows_;
    /// What the player hears when those from the rows are done.
    std::string when_done_;
};

}  // namespace vw::client
