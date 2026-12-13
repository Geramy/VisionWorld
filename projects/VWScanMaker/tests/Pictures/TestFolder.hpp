#pragma once

#import <Foundation/Foundation.h>

namespace vw::scan {

/// An empty folder that is gone after the test.
class TestFolder {
public:
    TestFolder() : url_([NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]]) {
        [NSFileManager.defaultManager createDirectoryAtURL:url_ withIntermediateDirectories:YES attributes:nil error:nil];
    }
    ~TestFolder() { [NSFileManager.defaultManager removeItemAtURL:url_ error:nil]; }
    TestFolder(const TestFolder&) = delete;
    TestFolder& operator=(const TestFolder&) = delete;

    [[nodiscard]] NSURL* url() const { return url_; }
    [[nodiscard]] NSURL* file(NSString* name) const { return [url_ URLByAppendingPathComponent:name]; }

private:
    NSURL* url_;
};

}  // namespace vw::scan
