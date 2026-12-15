#include <VWClient/Friends/FriendsBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/Groups/GroupsBridge.hpp>
#include <VWClientCore/Friends/FriendWords.hpp>

#include <utility>

namespace {

namespace land = vw::land;

static_assert(static_cast<int>(land::FriendState::TheyAsked) == VWFriendStateTheyAsked &&
              static_cast<int>(land::FriendState::YouAsked) == VWFriendStateYouAsked &&
              static_cast<int>(land::Openness::City) == VWOpennessCity &&
              static_cast<int>(land::Openness::Visits) == VWOpennessVisits);

VWOpenness openness_of(const std::optional<land::Openness>& openness) {
    return openness ? static_cast<VWOpenness>(*openness) : VWOpennessAsForAll;
}

}  // namespace

@implementation VWFriend

- (instancetype)initWithFriend:(const land::OwnFriend&)known
                      presence:(const land::FriendPresence&)presence {
    if (self = [super init]) {
        _person = static_cast<VWPersonNumber>(known.person);
        _name = vw::client::app_text(known.name);
        _state = static_cast<VWFriendState>(known.state);
        _openness = openness_of(known.openness);
        _isHere = presence.is_online;
        _whereabouts = vw::client::app_text(vw::client::FriendWords::about(presence));
        _canBeVisited = presence.player.has_value();
    }
    return self;
}

@end

@implementation VWFriends {
    std::shared_ptr<vw::client::FriendsLink> _link;
    std::shared_ptr<vw::client::TravelLink> _travels;
    vw::client::FriendsLink::View _view;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::FriendsLink>)link
                     travels:(std::shared_ptr<vw::client::TravelLink>)travels {
    if (self = [super init]) {
        _link = std::move(link);
        _travels = std::move(travels);
        _view = _link->view();
    }
    return self;
}

- (VWPersonNumber)ownPerson {
    return static_cast<VWPersonNumber>(_view->own);
}

- (BOOL)isGuest {
    return _view->is_guest;
}

- (VWGroups*)groups {
    return [[VWGroups alloc] initWithLink:_link];
}

- (NSArray<VWFriend*>*)everyone {
    NSMutableArray* all = [NSMutableArray array];
    for (const auto& known : _view->friends.all().friends) {
        [all addObject:[[VWFriend alloc]
                           initWithFriend:known
                                 presence:_view->friends.presence_of(known.person)]];
    }
    return all;
}

- (NSArray<VWFriend*>*)blocked {
    NSMutableArray* all = [NSMutableArray array];
    for (const auto& known : _view->friends.all().blocked) {
        [all addObject:[[VWFriend alloc] initWithFriend:{.person = known.person, .name = known.name}
                                               presence:{}]];
    }
    return all;
}

- (VWOpenness)openness {
    return static_cast<VWOpenness>(_view->friends.all().openness);
}

- (void)ask:(VWPersonNumber)person {
    _link->wish(land::AskFriend{vw::PersonId{person}});
}

- (void)end:(VWPersonNumber)person {
    _link->wish(land::EndFriendship{vw::PersonId{person}});
}

- (void)block:(VWPersonNumber)person name:(NSString*)name {
    _link->wish(land::BlockPerson{vw::PersonId{person}, name.UTF8String});
}

- (void)unblock:(VWPersonNumber)person {
    _link->wish(land::UnblockPerson{vw::PersonId{person}});
}

- (void)open:(VWOpenness)openness toFriend:(VWPersonNumber)person {
    _link->wish(land::OpenToFriend{vw::PersonId{person},
                                   openness == VWOpennessAsForAll
                                       ? std::nullopt
                                       : std::optional{static_cast<land::Openness>(openness)}});
}

- (void)openToAll:(VWOpenness)openness {
    _link->wish(land::OpenToFriends{static_cast<land::Openness>(openness)});
}

- (void)goTo:(VWPersonNumber)person {
    if (const auto player = _view->friends.presence_of(vw::PersonId{person}).player) {
        _travels->travel_to(*player);
    }
}

- (void)removeMeAndGiveLandTo:(VWPersonNumber)heir {
    _link->wish(land::RemoveMe{heir == 0 ? std::nullopt : std::optional{vw::PersonId{heir}}});
}

- (BOOL)isBeingRemoved {
    return _link->removal() == vw::client::Removal::Underway;
}

- (BOOL)isRemoved {
    const auto removal = _link->removal();
    return removal == vw::client::Removal::Done || self.isDeviceLeft;
}

- (BOOL)isDeviceLeft {
    return _link->removal() == vw::client::Removal::DeviceIsLeft;
}

+ (BOOL)leavesDevice {
#ifdef VW_WITH_NEXUS
    return YES;
#else
    return NO;
#endif
}

- (nullable NSString*)takeProblem {
    const auto refusal = _link->take_refusal();
    return refusal ? vw::client::app_text(vw::client::FriendWords::about(*refusal)) : nil;
}

@end
