#include <VWClient/App/WatchedSetting.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {
namespace {

std::atomic<std::uint64_t> count{0};

}  // namespace

std::uint64_t WatchedSetting::changes() {
    [[maybe_unused]] static const id watcher =
        [NSNotificationCenter.defaultCenter addObserverForName:NSUserDefaultsDidChangeNotification
                                                        object:nil
                                                         queue:nil
                                                    usingBlock:^(NSNotification*) {
                                                      count.fetch_add(1, std::memory_order_release);
                                                    }];
    return count.load(std::memory_order_acquire);
}

}  // namespace vw::client
