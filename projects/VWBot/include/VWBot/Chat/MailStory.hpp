#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWClientCore/Chat/ChatDraft.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Packets/Chat/VWChatReadPacket.hpp>

#include <algorithm>
#include <chrono>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// What Ann writes to Bob, her friend, and to a group of theirs. Between any two parts the
/// server may start again. Both must have entered the world.
template <typename Transport>
class MailStory {
public:
    using Client = client::WorldClient<Transport>;

    MailStory(Client& ann, Client& bob, typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), story_(std::move(let_time_pass)) {}

    /// Bob gets both messages and does not read them. Returns what went wrong.
    [[nodiscard]] std::vector<std::string> write() {
        const auto bob = story_.person_of(bob_);
        const GroupId group{story_.ask(ann_, land::FoundGroup{.name = kGroup}, "found a group")};
        story_.ask(ann_, land::InvitePerson{.group = group, .person = bob}, "invite Bob");
        story_.ask(bob_, land::JoinGroup{.group = group}, "join");
        expect_taken(ann_, bob, kToBob, std::nullopt);
        expect_taken(ann_, group, kToAll, std::nullopt);
        expect_both();
        return story_.take_problems();
    }

    /// They come again, and now he reads them.
    [[nodiscard]] std::vector<std::string> read() {
        expect_both();
        for (const auto& message : arrived_) {
            bob_.tell(packets::VWChatReadPacket{message.id});
        }
        wait();
        return story_.take_problems();
    }

    /// They do not come any more.
    [[nodiscard]] std::vector<std::string> read_nothing() {
        wait();
        if (!bob_.known().chat.take_messages().empty()) {
            story_.complain("a message came again after it was read");
        }
        return story_.take_problems();
    }

    /// After the friendship has ended.
    [[nodiscard]] std::vector<std::string> write_parted() {
        expect_taken(ann_, story_.person_of(bob_), kToBob, chat::Refusal::NotFriends);
        expect_taken(bob_, story_.person_of(ann_), kToBob, chat::Refusal::NotFriends);
        return story_.take_problems();
    }

private:
    static constexpr auto* kGroup = "Evening walk";
    static constexpr auto* kToBob = "See you at seven";
    static constexpr auto* kToAll = "Bring a lamp";

    void expect_taken(Client& who, const chat::Audience& audience, const std::string& text,
                      const std::optional<chat::Refusal>& refusal) {
        const auto request = who.ask(client::ChatDraft{audience, text});
        story_.expect("the server answers \"" + text + "\" as it should", [&] {
            return std::ranges::any_of(who.known().chat.take_answers(), [&](const auto& answer) {
                return answer.request() == request && answer.refusal() == refusal;
            });
        });
    }

    void expect_both() {
        story_.expect("both messages are there", [&] {
            std::ranges::move(bob_.known().chat.take_messages(), std::back_inserter(arrived_));
            return has_arrived(kToBob, story_.person_of(ann_)) && has_group_message();
        });
    }
    [[nodiscard]] bool has_arrived(const std::string& text, const chat::Audience& audience) const {
        return std::ranges::any_of(arrived_, [&](const chat::Message& message) {
            return message.text == text && message.audience == audience && message.name == "Ann";
        });
    }
    [[nodiscard]] bool has_group_message() const {
        return std::ranges::any_of(bob_.known_land().groups(), [&](const land::OwnGroup& group) {
            return group.name == kGroup && has_arrived(kToAll, group.group);
        });
    }

    void wait() {
        for (auto waited = std::chrono::milliseconds{}; waited < std::chrono::seconds{2};) {
            waited += story_.let_time_pass();
        }
    }

    Client& ann_;
    Client& bob_;
    Storyteller<Transport> story_;
    std::vector<chat::Message> arrived_;
};

}  // namespace vw::bot
