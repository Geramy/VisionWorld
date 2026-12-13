#include <VWClient/Input/FocusWatch.hpp>

#import <UIKit/UIKit.h>

namespace vw::client {

FocusWatch::FocusWatch()
    : on_gone_(watch(UIApplicationWillResignActiveNotification, false)),
      on_back_(watch(UIApplicationDidBecomeActiveNotification, true)) {}

FocusWatch::~FocusWatch() {
    [NSNotificationCenter.defaultCenter removeObserver:on_gone_];
    [NSNotificationCenter.defaultCenter removeObserver:on_back_];
}

id FocusWatch::watch(NSNotificationName name, bool has_focus) {
    const auto state = has_focus_;
    const auto take = ^(NSNotification*) {
      *state = has_focus;
    };
    return [NSNotificationCenter.defaultCenter addObserverForName:name
                                                          object:nil
                                                           queue:nil
                                                      usingBlock:take];
}

}  // namespace vw::client
