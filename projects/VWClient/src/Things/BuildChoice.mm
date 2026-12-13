#import <VWClient/Things/BuildChoice.h>

#include <VWClientCore/Things/ThingWords.hpp>

#include <string>

@implementation VWBuildChoice

- (instancetype)initWithWords:(const vw::client::ShapeWords&)words {
    if (self = [super init]) {
        _number = static_cast<NSInteger>(words.shape);
        _name = @(std::string{words.name}.c_str());
        _symbol = @(std::string{words.symbol}.c_str());
    }
    return self;
}

+ (NSArray<VWBuildChoice*>*)all {
    NSMutableArray<VWBuildChoice*>* all = [NSMutableArray array];
    for (const auto& words : vw::client::kShapeWords) {
        [all addObject:[[VWBuildChoice alloc] initWithWords:words]];
    }
    return all;
}

@end
