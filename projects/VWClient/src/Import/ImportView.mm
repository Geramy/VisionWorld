#import <VWClient/Import/ImportBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClientCore/Import/PreviewAdvice.hpp>
#include <VWClientCore/Import/PreviewPose.hpp>
#include <VWClientCore/Import/UnitGuess.hpp>

@implementation VWImportUnit

- (instancetype)initWithUnit:(const vw::client::UnitGuess::Unit&)unit {
    if (self = [super init]) {
        _name = @(std::string{unit.name}.c_str());
        _metres = unit.metres;
    }
    return self;
}

+ (NSArray<VWImportUnit*>*)all {
    NSMutableArray* units = [NSMutableArray array];
    for (const auto& unit : vw::client::UnitGuess::kUnits) {
        [units addObject:[[VWImportUnit alloc] initWithUnit:unit]];
    }
    return units;
}

@end

@implementation VWImportAdvice

- (instancetype)initWithAdvice:(const vw::client::PreviewAdvice&)advice {
    if (self = [super init]) {
        _words = @(advice.words.c_str());
        _cure = advice.cure.empty() ? nil : @(advice.cure.c_str());
        _metres = advice.scale;
    }
    return self;
}

@end

@implementation VWImportView

- (instancetype)initWithStage:(VWImportStage)stage
                         name:(const std::string&)name
                      problem:(const std::string&)problem {
    if (self = [super init]) {
        _stage = stage;
        _name = vw::client::app_text(name);
        _problem = problem.empty() ? nil : vw::client::app_text(problem);
        _advice = @[];
    }
    return self;
}

- (instancetype)initWithStage:(VWImportStage)stage news:(const vw::client::ImportNews&)news {
    const auto& [facts, report, bytes, refusal, share] = news;
    if (self = [self initWithStage:stage name:facts.name problem:{}]) {
        _bytes = static_cast<NSInteger>(bytes);
        _refusal = refusal.empty() ? nil : vw::client::app_text(refusal);
        _share = share;
        const vw::client::PreviewPose pose{.scale = report.scale, .is_tipped = report.is_tipped};
        const auto size = pose.size(facts);
        _width = size.x;
        _height = size.y;
        _depth = size.z;
        _metres = report.scale;
        _triangles = static_cast<NSInteger>(facts.triangles);
        _pictures = static_cast<NSInteger>(facts.pictures);
        NSMutableArray* advice = [NSMutableArray array];
        for (const auto& one : vw::client::PreviewAdvice::on(facts, report.scale)) {
            [advice addObject:[[VWImportAdvice alloc] initWithAdvice:one]];
        }
        _advice = advice;
    }
    return self;
}

@end
