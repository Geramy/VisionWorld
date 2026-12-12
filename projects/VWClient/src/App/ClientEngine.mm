#import <VWClient/App/ClientEngine.h>

#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Render/FrameLoop.hpp>

#include <memory>

using Report = std::atomic<vw::client::ConnectionReport>;

@implementation VWClientEngine {
    /// Each visit gets its own, so one that is still ending cannot speak for the next.
    std::shared_ptr<Report> _report;
}

- (instancetype)init {
    if (self = [super init]) {
        _report = std::make_shared<Report>();
    }
    return self;
}

- (void)runInLayer:(cp_layer_renderer_t)layer serverAddress:(NSString*)address {
    const auto report = std::make_shared<Report>();
    @synchronized(self) {
        _report = report;
    }
    vw::client::WorldConnection connection{address.UTF8String, report};
    vw::client::FrameLoop{layer, connection}.run();
}

- (NSString*)connectionText {
    @synchronized(self) {
        return @(_report->load().in_words().c_str());
    }
}

@end
