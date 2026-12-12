#import <VWClient/Menu/WindowKeeping.h>

#include <VWClientCore/Menu/WindowKeeper.hpp>

static_assert(static_cast<int>(vw::client::WindowStep::Open) == VWWindowStepOpen &&
              static_cast<int>(vw::client::WindowStep::Close) == VWWindowStepClose);

@implementation VWWindowKeeping {
    vw::client::WindowKeeper _keeper;
}

- (VWWindowStep)nextInWorld:(BOOL)isInWorld
                 isMenuOpen:(BOOL)isMenuOpen
                  hasWindow:(BOOL)hasWindow
                        now:(NSTimeInterval)now {
    return static_cast<VWWindowStep>(_keeper.next({.is_in_world = static_cast<bool>(isInWorld),
                                                   .is_menu_open = static_cast<bool>(isMenuOpen),
                                                   .has_window = static_cast<bool>(hasWindow)},
                                                  now));
}

@end
