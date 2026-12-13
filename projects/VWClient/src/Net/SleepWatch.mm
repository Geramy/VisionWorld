#include <VWClient/Net/SleepWatch.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <TargetConditionals.h>

#if TARGET_OS_OSX
#import <AppKit/AppKit.h>
#else
#import <UIKit/UIKit.h>
#endif

#include <utility>

#if !__has_feature(objc_arc)
#error "Without automatic reference counting the app leaks memory."
#endif

namespace vw::client {

SleepWatch::SleepWatch(std::function<void()> on_sleep, std::function<void()> on_wake) {
#if TARGET_OS_OSX
    center_ = NSWorkspace.sharedWorkspace.notificationCenter;
    NSString* const sleep = NSWorkspaceWillSleepNotification;
    NSString* const wake = NSWorkspaceDidWakeNotification;
#else
    center_ = NSNotificationCenter.defaultCenter;
    NSString* const sleep = UIApplicationDidEnterBackgroundNotification;
    NSString* const wake = UIApplicationWillEnterForegroundNotification;
#endif
    sleep_ = [center_ addObserverForName:sleep
                                  object:nil
                                   queue:nil
                              usingBlock:^(NSNotification*) {
                                  StartupLog::write("The app goes to sleep");
                                  on_sleep();
                              }];
    wake_ = [center_ addObserverForName:wake
                                 object:nil
                                  queue:nil
                             usingBlock:^(NSNotification*) {
                                 StartupLog::write("The app is awake");
                                 on_wake();
                             }];
}

SleepWatch::~SleepWatch() {
    [center_ removeObserver:sleep_];
    [center_ removeObserver:wake_];
}

}  // namespace vw::client
