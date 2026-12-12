#include <VWClient/Groups/GroupsBridge.hpp>

#include <VWClient/App/AppText.hpp>

#include <utility>

namespace land = vw::land;

@implementation VWGroup

- (instancetype)initWithGroup:(const land::OwnGroup&)group {
    if (self = [super init]) {
        _number = static_cast<uint64_t>(group.group);
        _name = vw::client::app_text(group.name);
        _isInvitation = group.is_invitation;
        _isHead = !group.is_invitation && group.role == land::RoleId::Head;
    }
    return self;
}

@end

@implementation VWGroups {
    std::shared_ptr<vw::client::FriendsLink> _link;
    vw::client::FriendsLink::View _view;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::FriendsLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        _view = _link->view();
    }
    return self;
}

- (NSArray<VWGroup*>*)all {
    NSMutableArray* all = [NSMutableArray array];
    for (const auto& group : _view->groups) {
        [all addObject:[[VWGroup alloc] initWithGroup:group]];
    }
    return all;
}

- (void)found:(NSString*)name {
    const char* typed = name.UTF8String;
    _link->wish(land::FoundGroup{typed != nullptr ? typed : ""});
}

- (void)invite:(VWPersonNumber)person to:(uint64_t)group {
    _link->wish(land::InvitePerson{vw::GroupId{group}, vw::PersonId{person}});
}

- (void)join:(uint64_t)group {
    _link->wish(land::JoinGroup{vw::GroupId{group}});
}

- (void)leave:(uint64_t)group {
    _link->wish(land::RemoveMember{vw::GroupId{group}, _view->own});
}

- (void)end:(uint64_t)group {
    _link->wish(land::DissolveGroup{vw::GroupId{group}});
}

@end
