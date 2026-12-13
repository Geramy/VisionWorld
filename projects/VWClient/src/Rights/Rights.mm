#include <VWClient/Rights/RightsBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClientCore/Options/GiveOption.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <variant>

namespace land = vw::land;

namespace {

using land::Action;
using Given = land::LandAccess::Given;

static_assert(static_cast<int>(vw::client::Visitors::Friends) == VWVisitorsFriends &&
              static_cast<int>(vw::client::Visitors::Nobody) == VWVisitorsNobody);

/// Everyone and the friends of the owner are what `visitors` is about.
bool is_holder(const land::Subject& subject) {
    return !std::holds_alternative<land::Everyone>(subject) &&
           !std::holds_alternative<land::OwnersFriends>(subject);
}

land::Subject subject_of(const land::LandOwner& who) {
    if (const auto* group = std::get_if<vw::GroupId>(&who)) {
        return land::GroupMembers{.group = *group, .role = {}};
    }
    return std::get<vw::PersonId>(who);
}

std::string key_of(const land::Subject& subject) {
    std::string key = std::to_string(subject.index());
    if (const auto* person = std::get_if<vw::PersonId>(&subject)) {
        key += "-" + std::to_string(static_cast<std::uint64_t>(*person));
    } else if (const auto* members = std::get_if<land::GroupMembers>(&subject)) {
        key += "-" + std::to_string(static_cast<std::uint64_t>(members->group));
        if (members->role) {
            key += "-" + std::to_string(static_cast<unsigned>(*members->role));
        }
    } else if (const auto* neighbours = std::get_if<land::Neighbours>(&subject)) {
        key += "-" + std::to_string(static_cast<std::uint64_t>(neighbours->region));
    }
    return key;
}

land::ActionSet with(land::ActionSet actions, Action action, bool is_allowed) {
    const land::ActionSet one{action};
    return is_allowed ? actions | one
                      : land::ActionSet::from_bits(
                            static_cast<std::uint8_t>(actions.bits() & ~one.bits()));
}

Action action_of(VWLandRight right) {
    switch (right) {
        case VWLandRightCome: return Action::Enter;
        case VWLandRightBuild: return Action::Build;
        case VWLandRightMoveThings: return Action::MoveObjects;
        case VWLandRightDecide: return Action::Manage;
    }
    return Action::Enter;
}

}  // namespace

@interface VWRightHolder ()
- (instancetype)initWithGiven:(Given)given;
- (const Given&)given;
@end

@implementation VWRightHolder {
    Given _given;
}

- (instancetype)initWithGiven:(Given)given {
    if (self = [super init]) {
        _given = std::move(given);
        _key = @(key_of(_given.to).c_str());
        _name = vw::client::app_text(_given.name);
        _isGroup = !std::holds_alternative<vw::PersonId>(_given.to);
    }
    return self;
}

- (const Given&)given {
    return _given;
}

- (BOOL)has:(VWLandRight)right {
    return _given.grant.actions.contains(action_of(right));
}

@end

@implementation VWRights {
    std::shared_ptr<vw::client::RightsLink> _link;
    std::shared_ptr<vw::client::FriendsLink> _friends;
    std::shared_ptr<const vw::client::RightsLink::View> _view;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::RightsLink>)link
                     friends:(std::shared_ptr<vw::client::FriendsLink>)friends {
    if (self = [super init]) {
        _link = std::move(link);
        _friends = std::move(friends);
        _view = _link->view();
    }
    return self;
}

- (BOOL)isKnown {
    return _view->access.has_value();
}

- (NSString*)city {
    return vw::client::app_text(_view->place.city);
}

- (BOOL)isOfGroup {
    return _view->place.is_of_group;
}

- (BOOL)isOwn {
    return _view->place.is_own;
}

- (VWVisitors)visitors {
    return _view->access ? static_cast<VWVisitors>(vw::client::visitors_of(*_view->access))
                         : VWVisitorsEveryone;
}

- (NSArray<VWRightHolder*>*)holders {
    NSMutableArray* all = [NSMutableArray array];
    if (_view->access) {
        for (const auto& given : _view->access->given) {
            if (is_holder(given.to)) {
                [all addObject:[[VWRightHolder alloc] initWithGiven:given]];
            }
        }
    }
    return all;
}

- (NSArray<VWRightHolder*>*)candidates {
    NSMutableArray* all = [NSMutableArray array];
    if (!_view->access) {
        return all;
    }
    for (const auto& one : vw::client::Heir::of(*_friends->view())) {
        const auto subject = subject_of(one.who);
        const auto& given = _view->access->given;
        if (std::ranges::find(given, subject, &Given::to) == given.end()) {
            [all addObject:[[VWRightHolder alloc] initWithGiven:{subject, {}, one.name}]];
        }
    }
    return all;
}

- (void)letIn:(VWVisitors)visitors {
    if (!_view->access) {
        return;
    }
    const auto wanted = static_cast<vw::client::Visitors>(visitors);
    for (const auto& right : vw::client::requests_for(*_view->access, wanted)) {
        _link->give(right, {});
    }
}

- (void)change:(VWRightHolder*)holder right:(VWLandRight)right to:(BOOL)isAllowed {
    const auto& given = holder.given;
    const auto actions = with(given.grant.actions, action_of(right), isAllowed);
    _link->give({_view->place.area, given.to, {actions, given.grant.term}}, given.name);
}

- (void)remove:(VWRightHolder*)holder {
    _link->give({_view->place.area, holder.given.to, {}}, {});
}

- (nullable NSString*)takeProblem {
    const auto problem = _link->take_problem();
    return problem.empty() ? nil : @(problem.c_str());
}

@end
