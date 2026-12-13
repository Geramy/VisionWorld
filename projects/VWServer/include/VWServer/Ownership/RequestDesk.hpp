#pragma once

#include <VWServer/Ownership/AccessReader.hpp>
#include <VWServer/Ownership/CityRoom.hpp>
#include <VWServer/Ownership/CityUseReader.hpp>
#include <VWServer/Ownership/LandDeeds.hpp>
#include <VWServer/Ownership/LandInspector.hpp>
#include <VWServer/Ownership/LandRecords.hpp>
#include <VWServer/Ownership/LandVisitor.hpp>
#include <VWServer/Ownership/OwnershipRules.hpp>
#include <VWServer/Ownership/WaitingRequests.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>
#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWLandAccessPacket.hpp>
#include <VWShared/Packets/Land/VWLandAccessQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>
#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>
#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <variant>

namespace vw::server {

/// Takes what visitors ask for and what they want to know, but not without end.
template <typename Store>
class RequestDesk {
public:
    using Office = typename LandRecords<Store>::Office;

    /// Nobody can have the city `kept_for_all`.
    RequestDesk(LandRecords<Store>& records, const OwnershipRules& rules,
                const land::CityPlace& kept_for_all)
        : records_(records),
          room_(records.books().land, kept_for_all),
          request_limit_(rules.requests_in_a_row, rules.time_per_request),
          question_limit_(rules.questions_in_a_row, rules.time_per_question) {}

    /// Takes a packet with a land::LandRequest, GroupRequest, FriendRequest or WearLook.
    /// Empty when the answer comes later, from `answer_for`.
    template <typename Request>
    [[nodiscard]] std::optional<packets::VWLandAnswerPacket> ask(PeerId peer, LandVisitor& visitor,
                                                                 const Request& packet,
                                                                 TimePoint now) {
        const auto& deed = packet.deed();
        const auto ticket = take(visitor, deed, now);
        if (!ticket) {
            return packets::VWLandAnswerPacket::refused(packet.request(), ticket.refusal());
        }
        if constexpr (std::is_same_v<std::decay_t<decltype(deed)>, land::FriendRequest>) {
            if (std::holds_alternative<land::RemoveMe>(deed)) {
                visitor.removed_and_gone_by = now + kTimeToGo;
            }
        }
        waiting_.add(*ticket, peer, packet.request(), Deeds::made_by(deed));
        return std::nullopt;
    }
    /// Empty for someone who asks too often.
    [[nodiscard]] std::optional<packets::VWLandFactsPacket> ask(
        PeerId peer, LandVisitor& visitor, const packets::VWLandQuestionPacket& packet,
        TimePoint now) {
        if (!question_limit_.allows(number(peer), now)) {
            return std::nullopt;
        }
        const LandInspector inspector{records_.office(), asker(visitor), records_.real_time()};
        return packets::VWLandFactsPacket{
            packet.request(), inspector.look_at(packet.place(), room_)};
    }
    [[nodiscard]] std::optional<packets::VWLandAccessPacket> ask(
        PeerId peer, LandVisitor& visitor, const packets::VWLandAccessQuestionPacket& packet,
        TimePoint now) {
        if (!question_limit_.allows(number(peer), now)) {
            return packets::VWLandAccessPacket{packet.request(), land::Refusal::TooOften};
        }
        const AccessReader reader{records_.books(), records_.office().permissions()};
        const auto access = reader.read(visitor.person, packet.area(), records_.real_time());
        return access ? packets::VWLandAccessPacket{packet.request(), *access}
                      : packets::VWLandAccessPacket{packet.request(), access.refusal()};
    }
    /// Empty for someone who asks too often.
    [[nodiscard]] std::optional<packets::VWCityUsesPacket> ask(
        PeerId peer, LandVisitor&, const packets::VWCityUsesQuestionPacket& packet, TimePoint now) {
        if (!question_limit_.allows(number(peer), now)) {
            return std::nullopt;
        }
        const CityUseReader reader{records_.books().land, room_.kept_for_all()};
        return packets::VWCityUsesPacket{
            packet.request(), std::make_shared<const land::CityUses>(
                                  reader.read(packet.around(), packet.metres()))};
    }

    /// Empty when no player asked for what was settled.
    [[nodiscard]] auto answer_for(land::Ticket ticket,
                                  const land::Outcome<land::LandChanges>& outcome) {
        return waiting_.take(ticket, outcome);
    }

private:
    using Deeds = LandDeeds<Office>;

    /// Longer than it takes to store the removal and to tell them.
    static constexpr std::chrono::seconds kTimeToGo{60};

    template <typename Id>
    [[nodiscard]] static std::string number(Id id) {
        return std::to_string(static_cast<std::uint64_t>(id));
    }
    [[nodiscard]] static land::Asker asker(const LandVisitor& visitor) {
        return {visitor.person, visitor.device};
    }

    template <typename Deed>
    [[nodiscard]] land::Outcome<land::Ticket> take(LandVisitor& visitor, const Deed& deed,
                                                   TimePoint now) {
        if (visitor.person == PersonId{}) {
            return land::Refusal::NoSuchPerson;
        }
        if (!request_limit_.allows(number(visitor.person), now)) {
            return land::Refusal::TooOften;
        }
        if (const auto refusal = objection_to(deed, visitor, now)) {
            return *refusal;
        }
        return Deeds{records_.office(), asker(visitor), records_.real_time()}.carry_out(deed);
    }

    /// What the land office does not know about.
    [[nodiscard]] std::optional<land::Refusal> objection_to(const land::LandRequest& deed,
                                                            LandVisitor& visitor,
                                                            TimePoint now) const {
        if (const auto* claim = std::get_if<land::ClaimCity>(&deed)) {
            return room_.is_kept(claim->place) ? std::optional{land::Refusal::KeptForAll}
                                               : std::nullopt;
        }
        const auto* let_go = std::get_if<land::LetGo>(&deed);
        if (let_go == nullptr) {
            return std::nullopt;
        }
        if (const auto refusal =
                records_.office().refusal_of(asker(visitor), records_.real_time(),
                                             &land::AreaCommands::let_go, let_go->area)) {
            return refusal;
        }
        const auto* area = records_.books().land.areas().find(let_go->area);
        return area != nullptr && visitor.letting_go.confirms(*area, now)
                   ? std::nullopt
                   : std::optional{land::Refusal::AskedOnce};
    }
    [[nodiscard]] static std::optional<land::Refusal> objection_to(const auto&, LandVisitor&,
                                                                   TimePoint) {
        return std::nullopt;
    }

    LandRecords<Store>& records_;
    CityRoom room_;
    ArrivalLimit request_limit_;
    ArrivalLimit question_limit_;
    WaitingRequests<typename Deeds::Made> waiting_;
};

}  // namespace vw::server
