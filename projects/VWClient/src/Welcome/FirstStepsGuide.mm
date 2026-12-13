#include <VWClient/Welcome/FirstStepsGuideBridge.hpp>

#include <VWClientCore/Welcome/FirstSteps.hpp>

#include <utility>

static_assert(static_cast<NSInteger>(vw::client::FirstSteps::Step::OpenMenu) == VWFirstStepOpenMenu &&
              static_cast<NSInteger>(vw::client::FirstSteps::Step::Done) == VWFirstStepDone);

@implementation VWFirstStepsGuide {
    std::shared_ptr<const std::atomic<float>> _metres;
    vw::client::FirstSteps _steps;
    BOOL _wasInWorld;
}

- (instancetype)initWithMetres:(std::shared_ptr<const std::atomic<float>>)metres {
    if (self = [super init]) {
        _metres = std::move(metres);
    }
    return self;
}

- (void)begin {
    _steps.begin();
}

- (VWFirstStep)stepInWorld:(BOOL)isInWorld menuOpen:(BOOL)isMenuOpen {
    if (isInWorld) {
        _steps.advance(*_metres, isMenuOpen, NSProcessInfo.processInfo.systemUptime);
    } else if (_wasInWorld) {
        _steps.end();
    }
    _wasInWorld = isInWorld;
    return static_cast<VWFirstStep>(_steps.step());
}

@end
