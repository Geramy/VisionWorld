#include <VWClient/Debug/StartupLog.hpp>

#import <Foundation/Foundation.h>

#include <mutex>

namespace vw::client {
namespace {

/// Earlier launches stay in the file until it is this long.
constexpr unsigned long long kMaxBytes = 64 * 1024;

NSString* time_text() {
    return [NSDate.date descriptionWithLocale:nil];
}

NSFileHandle* open_log() {
    NSURL* folder = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
                                                         inDomains:NSUserDomainMask]
                        .firstObject;
    NSURL* path = [folder URLByAppendingPathComponent:@"startup.log"];
    if (![NSFileManager.defaultManager fileExistsAtPath:path.path]) {
        [NSData.data writeToURL:path atomically:NO];
    }
    NSFileHandle* file = [NSFileHandle fileHandleForWritingToURL:path error:nil];
    if ([file seekToEndOfFile] > kMaxBytes) {
        [file truncateFileAtOffset:0];
    }
    NSBundle* app = NSBundle.mainBundle;
    NSArray* arguments = NSProcessInfo.processInfo.arguments;
    NSString* header = [NSString
        stringWithFormat:@"\n%@  Started version %@ on %@ with %@\n", time_text(),
                         [app objectForInfoDictionaryKey:@"CFBundleShortVersionString"],
                         NSProcessInfo.processInfo.operatingSystemVersionString,
                         [[arguments subarrayWithRange:NSMakeRange(1, arguments.count - 1)]
                             componentsJoinedByString:@" "]];
    [file writeData:[header dataUsingEncoding:NSUTF8StringEncoding] error:nil];
    return file;
}

}  // namespace

void StartupLog::write(std::string_view line) {
    static std::mutex mutex;
    const std::lock_guard lock{mutex};
    static NSFileHandle* const file = open_log();
    static const CFAbsoluteTime started_at = CFAbsoluteTimeGetCurrent();

    NSString* words = [[NSString alloc] initWithBytes:line.data()
                                               length:line.size()
                                             encoding:NSUTF8StringEncoding];
    NSLog(@"%@", words);
    NSString* text = [NSString
        stringWithFormat:@"%8.2f s  %@\n", CFAbsoluteTimeGetCurrent() - started_at, words];
    [file writeData:[text dataUsingEncoding:NSUTF8StringEncoding] error:nil];
}

}  // namespace vw::client
