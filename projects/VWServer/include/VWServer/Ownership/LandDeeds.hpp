#pragma once

#include <VWLand/Office/AreaCommands.hpp>
#include <VWLand/Office/Asker.hpp>
#include <VWLand/Office/LandOffice.hpp>
#include <VWLand/Office/PeopleCommands.hpp>
#include <VWShared/Avatar/WearLook.hpp>
#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Land/GroupRequest.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <cstdint>
#include <variant>
#include <vector>

namespace vw::server {

/// Brings what a person asks for to the land office. What is not here cannot be asked
/// for, however a packet is made.
template <typename Office>
class LandDeeds {
public:
    using Result = land::Outcome<land::Ticket>;

    LandDeeds(Office& office, const land::Asker& by, land::Time now)
        : office_(office), by_(by), now_(now) {}

    /// A land::LandRequest, land::GroupRequest or land::FriendRequest.
    template <typename Request>
    [[nodiscard]] Result carry_out(const Request& deed) {
        return std::visit(*this, deed);
    }
    [[nodiscard]] Result carry_out(const avatar::WearLook& wear) {
        return run(&Group::wear, wear.look);
    }

    Result operator()(const land::ClaimCity& claim) {
        return run(&Area::claim, claim.place, claim.name);
    }
    Result operator()(const land::SplitArea& split) {
        return run(&Area::split, split.area, split.piece);
    }
    Result operator()(const land::MergeAreas& merge) {
        return run(&Area::merge, merge.area, merge.other);
    }
    Result operator()(const land::GiveArea& give) {
        return run(&Area::transfer, give.area, give.to);
    }
    Result operator()(const land::SetRoad& road) {
        return run(&Area::set_road, road.area, road.is_road);
    }
    Result operator()(const land::GiveRight& right) {
        return run(&Area::give, right.area, right.to, right.grant);
    }
    Result operator()(const land::BanPerson& ban) {
        return run(&Area::ban, ban.area, ban.person, ban.term);
    }
    Result operator()(const land::UnbanPerson& unban) {
        return run(&Area::unban, unban.area, unban.person);
    }

    Result operator()(const land::RenameCity& rename) {
        return run(&Area::rename, rename.area, rename.name);
    }
    Result operator()(const land::LetGo& let_go) { return run(&Area::let_go, let_go.area); }

    Result operator()(const land::FoundGroup& found) {
        return run(&Group::found_group, found.name);
    }
    Result operator()(const land::InvitePerson& invite) {
        return run(&Group::invite, invite.group, invite.person);
    }
    Result operator()(const land::JoinGroup& join) { return run(&Group::join, join.group); }
    Result operator()(const land::RemoveMember& remove) {
        return run(&Group::remove, remove.group, remove.person);
    }
    Result operator()(const land::AssignRole& assign) {
        return run(&Group::assign, assign.group, assign.person, assign.role);
    }
    Result operator()(const land::DissolveGroup& dissolve) {
        return run(&Group::dissolve, dissolve.group);
    }

    Result operator()(const land::AskFriend& ask) { return run(&Group::befriend, ask.person); }
    Result operator()(const land::EndFriendship& end) {
        return run(&Group::unfriend, end.person);
    }
    Result operator()(const land::BlockPerson& block) {
        return run(&Group::block, block.person, block.name);
    }
    Result operator()(const land::UnblockPerson& unblock) {
        return run(&Group::unblock, unblock.person);
    }
    Result operator()(const land::OpenToFriend& open) {
        return run(&Group::open_to, open.person, open.openness);
    }
    Result operator()(const land::OpenToFriends& open) {
        return run(&Group::open_to_all, open.openness);
    }

    /// Land that cannot change hands stays behind like that of anyone who is no more.
    Result operator()(const land::RemoveMe& remove) {
        if (remove.heir) {
            if (!office_.books().people.are_friends(by_.person, *remove.heir)) {
                return land::Refusal::NoSuchPerson;
            }
            std::vector<AreaId> own;
            office_.books().land.areas().for_each([&](const land::LandArea& area) {
                if (area.is_owned_by(by_.person)) {
                    own.push_back(area.id);
                }
            });
            for (const auto area : own) {
                const auto given = run(&Area::transfer, area, land::LandOwner{*remove.heir});
                if (!given && given.refusal() == land::Refusal::Busy) {
                    return given;
                }
            }
        }
        return office_.operate(now_, &land::OperatorCommands::remove, by_.person);
    }

    /// Finds the id of what a deed made among the changes that came of it, or 0.
    using Made = std::uint64_t (*)(const land::LandChanges&);

    [[nodiscard]] static Made made_by(const land::LandRequest& deed) {
        if (std::holds_alternative<land::ClaimCity>(deed)) {
            return [](const auto& changes) { return number(changes.land.cities.put.front().id); };
        }
        if (std::holds_alternative<land::SplitArea>(deed)) {
            return [](const auto& changes) { return number(changes.land.areas.put.back().id); };
        }
        return nothing;
    }
    [[nodiscard]] static Made made_by(const land::GroupRequest& deed) {
        if (std::holds_alternative<land::FoundGroup>(deed)) {
            return [](const auto& changes) { return number(changes.people.groups.put.front().id); };
        }
        return nothing;
    }
    [[nodiscard]] static Made made_by(const land::FriendRequest&) { return nothing; }
    [[nodiscard]] static Made made_by(const avatar::WearLook&) { return nothing; }

private:
    using Area = land::AreaCommands;
    using Group = land::PeopleCommands;

    template <typename Id>
    static std::uint64_t number(Id id) {
        return static_cast<std::uint64_t>(id);
    }
    static std::uint64_t nothing(const land::LandChanges&) { return 0; }

    template <typename Command, typename... Given>
    Result run(Command command, const Given&... given) {
        return office_.run(by_, now_, command, given...);
    }

    Office& office_;
    land::Asker by_;
    land::Time now_;
};

}  // namespace vw::server
