#include <VWClient/Things/BuildingBridge.hpp>

#include <utility>

@implementation VWBuilding {
    std::shared_ptr<vw::client::OptionsHelper> _options;
}

- (instancetype)initWithOptions:(std::shared_ptr<vw::client::OptionsHelper>)options {
    if (self = [super init]) {
        _options = std::move(options);
    }
    return self;
}

// Nobody presses so fast that one of these is full.
- (void)place:(VWBuildChoice*)shape {
    static_cast<void>(_options->link().to_build.post({.form = {.shape = static_cast<vw::things::Shape>(shape.number)}}));
}

- (void)takeBackLastChange {
    static_cast<void>(_options->link().steps_back.post({}));
}

@end
