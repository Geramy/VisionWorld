#pragma once

#import <Foundation/Foundation.h>

#include <functional>

namespace vw::client {

/// Hears from the system that it is about to stop the app, and that the app goes on: on a
/// phone that shows another one, on a headset that was taken off, on a Mac that sleeps. Not
/// every sleep is announced, see AwayLink.
class SleepWatch {
public:
    /// Both come on the main thread.
    SleepWatch(std::function<void()> on_sleep, std::function<void()> on_wake);
    ~SleepWatch();
    SleepWatch(const SleepWatch&) = delete;
    SleepWatch& operator=(const SleepWatch&) = delete;

private:
    NSNotificationCenter* center_;
    id<NSObject> sleep_;
    id<NSObject> wake_;
};

}  // namespace vw::client
