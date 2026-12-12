#import <VWClient/Menu/MenuTrail.h>

#include <VWClientCore/Menu/MenuState.hpp>

#include <optional>

namespace {

std::vector<std::string> strings_of(NSArray<NSString*>* names) {
    std::vector<std::string> strings;
    for (NSString* name in names) {
        strings.emplace_back(name.UTF8String);
    }
    return strings;
}

}  // namespace

@implementation VWMenuTrail {
    std::optional<vw::client::MenuState> _state;
}

- (instancetype)initWithPages:(NSArray<NSString*>*)pages {
    if (self = [super init]) {
        _state.emplace(strings_of(pages));
    }
    return self;
}

- (void)enterWorld {
    _state->enter_world();
}

- (void)leaveWorld {
    _state->leave_world();
}

- (void)toggle {
    _state->toggle();
}

- (void)close {
    _state->close();
}

- (void)press:(NSString*)page {
    _state->press(page.UTF8String);
}

- (void)open:(NSString*)page {
    _state->open(page.UTF8String);
}

- (void)show:(NSArray<NSString*>*)trail {
    _state->show(strings_of(trail));
}

- (BOOL)isOpen {
    return _state->is_open();
}

- (NSArray<NSString*>*)pages {
    NSMutableArray<NSString*>* names = [NSMutableArray new];
    for (const auto& page : _state->trail()) {
        [names addObject:@(page.c_str())];
    }
    return names;
}

@end
