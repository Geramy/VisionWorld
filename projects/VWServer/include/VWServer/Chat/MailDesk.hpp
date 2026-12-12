#pragma once

#include <VWServer/Chat/MailRoom.hpp>
#include <VWServer/Chat/MailRules.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>
#include <VWShared/Packets/Chat/VWChatLostPacket.hpp>
#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace vw::server {

/// Takes messages to friends and groups, and brings them once they are stored, or when
/// the reader comes. A message stays stored until the reader has read it.
template <typename Store>
class MailDesk {
public:
    MailDesk(std::shared_ptr<Store> store, const ChatRules& rules)
        : rules_(rules), room_(std::move(store), rules) {}

    /// Why it cannot be sent. Otherwise step() answers once it is stored.
    [[nodiscard]] std::optional<chat::Refusal> hear(const PlayerSession& from,
                                                    std::uint32_t request, chat::Message message,
                                                    const SessionTable& sessions,
                                                    const land::People& people) {
        const MailRules rules{people};
        const auto writer = from.person();
        if (const auto refusal = rules.refusal_for(writer, message.audience)) {
            return refusal;
        }
        auto readers = rules.readers_of(writer, message.audience);
        if (readers.size() > rules_.largest_group_with_mail) {
            const auto here = everyone_in(sessions);
            std::erase_if(readers, [&](PersonId reader) { return !here.contains(reader); });
        }
        if (std::holds_alternative<PersonId>(message.audience)) {
            message.audience = writer;
        }
        const auto id = message.id;
        if (!room_.post({.message = std::move(message), .readers = std::move(readers)})) {
            return chat::Refusal::Busy;
        }
        writers_.emplace(id, Writer{from.peer(), request});
        return std::nullopt;
    }

    /// The player has read a message.
    void read(const PlayerSession& by, MessageId message) {
        const auto found = carried_.find(by.peer());
        if (found != carried_.end() && found->second.erase(message) != 0) {
            room_.forget(by.person(), message);
        }
    }

    void left(PeerId peer) { carried_.erase(peer); }

    /// One step of the world.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const SessionTable& sessions,
              const land::People& people) {
        for (const auto& [peer, session] : sessions) {
            if (session.person() != PersonId{} && carried_.try_emplace(peer).second) {
                room_.fetch(session.person());
            }
        }
        const auto posted = room_.take_posted();
        const auto fetched = room_.take_fetched();
        if (!posted.empty() || !fetched.empty()) {
            const auto here = everyone_in(sessions);
            for (const auto& one : posted) {
                answer(transport, one);
                if (one.keeping == Store::Keeping::Kept) {
                    const auto mail = std::make_shared<const land::Mail>(
                        land::Mail{.message = one.letter.message, .is_notice = false});
                    for (const auto reader : one.letter.readers) {
                        put_out(here, reader, mail, people);
                    }
                }
            }
            for (const auto& one : fetched) {
                for (const auto& mail : one.mail) {
                    put_out(here, one.reader, std::make_shared<const land::Mail>(mail), people);
                }
            }
        }
        carry(transport);
    }

    /// Waits until all is stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return room_.finish(timeout); }

private:
    /// More than this is not put on top of what already waits for a headset. The rest
    /// comes on their next visit.
    static constexpr std::size_t kMaxWaitingBytes = std::size_t{1024} * 1024;

    struct Writer {
        PeerId peer{};
        std::uint32_t request = 0;
    };
    using People = std::multimap<PersonId, PeerId>;
    using SharedMail = std::shared_ptr<const land::Mail>;

    [[nodiscard]] static People everyone_in(const SessionTable& sessions) {
        People here;
        for (const auto& [peer, session] : sessions) {
            here.emplace(session.person(), peer);
        }
        return here;
    }

    template <typename Transport>
    void answer(net::ITransport<Transport>& transport, const typename MailRoom<Store>::Posted& one) {
        using Keeping = typename Store::Keeping;
        const auto& message = one.letter.message;
        const auto writer = writers_.extract(message.id).mapped();
        transport.send(writer.peer,
                       one.keeping == Keeping::Kept
                           ? packets::VWChatAnswerPacket::sent(writer.request, message.id,
                                                               message.sent_at_ms)
                           : packets::VWChatAnswerPacket::refused(
                                 writer.request, one.keeping == Keeping::Full
                                                     ? chat::Refusal::Full
                                                     : chat::Refusal::Busy));
    }

    void put_out(const People& here, PersonId reader, const SharedMail& mail,
                 const land::People& people) {
        if (!MailRules{people}.may_read(reader, *mail)) {
            return;
        }
        for (auto [at, end] = here.equal_range(reader); at != end; ++at) {
            waiting_.emplace_back(at->second, mail);
        }
    }

    /// A limited number in each step, whatever people write.
    template <typename Transport>
    void carry(net::ITransport<Transport>& transport) {
        for (auto left = rules_.copies_per_step; left > 0 && !waiting_.empty(); --left) {
            const auto [peer, mail] = std::move(waiting_.front());
            waiting_.pop_front();
            const auto found = carried_.find(peer);
            if (found == carried_.end() || transport.unsent_bytes(peer) >= kMaxWaitingBytes ||
                !found->second.insert(mail->message.id).second) {
                continue;
            }
            if (mail->is_notice) {
                transport.send(peer, packets::VWChatLostPacket{mail->message.id,
                                                               mail->message.audience,
                                                               mail->message.sent_at_ms});
            } else {
                transport.send(peer, packets::VWChatMessagePacket{mail->message});
            }
        }
    }

    ChatRules rules_;
    std::map<MessageId, Writer> writers_;
    /// What each player in the world was sent and has not read.
    std::map<PeerId, std::set<MessageId>> carried_;
    std::deque<std::pair<PeerId, SharedMail>> waiting_;
    MailRoom<Store> room_;
};

}  // namespace vw::server
