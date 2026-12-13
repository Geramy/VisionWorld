#include <VWClient/Models/WorldCache.hpp>

#import <Foundation/Foundation.h>

namespace vw::client {

std::filesystem::path WorldCache::folder(const char* name) {
    NSString* caches = NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES).firstObject;
    return std::filesystem::path{caches.fileSystemRepresentation} / name;
}

std::uint64_t WorldCache::free_for_others() {
    NSURL* caches = [NSFileManager.defaultManager URLsForDirectory:NSCachesDirectory
                                                         inDomains:NSUserDomainMask].firstObject;
    NSArray<NSURLResourceKey>* keys = @[ NSURLVolumeAvailableCapacityKey, NSURLVolumeAvailableCapacityForOpportunisticUsageKey ];
    NSDictionary<NSURLResourceKey, id>* room = [caches resourceValuesForKeys:keys error:nil];
    const auto all = [room[NSURLVolumeAvailableCapacityKey] unsignedLongLongValue];
    const auto ours = [room[NSURLVolumeAvailableCapacityForOpportunisticUsageKey] unsignedLongLongValue];
    return all > ours ? all - ours : 0;
}

}  // namespace vw::client
