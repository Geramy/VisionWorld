#include <VWServer/Chat/MailRules.hpp>

namespace vw::server {

std::optional<chat::Refusal> MailRules::refusal_for(PersonId writer,
                                                    const chat::Audience& audience) const {
    if (const auto* friend_ = std::get_if<PersonId>(&audience)) {
        return people_.are_friends(writer, *friend_) ? std::nullopt
                                                     : std::optional{chat::Refusal::NotFriends};
    }
    const auto* id = std::get_if<GroupId>(&audience);
    const auto* group = id == nullptr ? nullptr : people_.groups().find(*id);
    return group != nullptr && group->members.contains(writer)
               ? std::nullopt
               : std::optional{chat::Refusal::NotInGroup};
}

std::vector<PersonId> MailRules::readers_of(PersonId writer,
                                            const chat::Audience& audience) const {
    if (const auto* friend_ = std::get_if<PersonId>(&audience)) {
        return {*friend_};
    }
    std::vector<PersonId> readers;
    if (const auto* group = people_.groups().find(std::get<GroupId>(audience))) {
        for (const auto& [member, role] : group->members) {
            if (member != writer) {
                readers.push_back(member);
            }
        }
    }
    return readers;
}

bool MailRules::may_read(PersonId reader, const land::Mail& mail) const {
    const auto& message = mail.message;
    if (mail.is_notice) {
        return true;
    }
    if (std::holds_alternative<PersonId>(message.audience)) {
        return people_.are_friends(reader, message.from);
    }
    const auto* group = people_.groups().find(std::get<GroupId>(message.audience));
    return group != nullptr && group->members.contains(reader) &&
           !people_.has_blocked(reader, message.from) &&
           !people_.has_blocked(message.from, reader);
}

}  // namespace vw::server
