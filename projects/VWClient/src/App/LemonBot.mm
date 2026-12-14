#import <VWClient/App/Visit.hpp>

@implementation VWWorldEngine (LemonBot)

- (void)requestLemonBot:(BOOL)spawn {
    [self visit]->companion_wish->publish(spawn);
}

@end
