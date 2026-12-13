#import <VWClient/App/OpenWorld.h>

@implementation VWOpenWorld

+ (NSString*)warning {
#ifdef VW_WITH_PUBLIC_WORLD
    return @"This is a test world. Others can read along, so write nothing private.";
#else
    return nil;
#endif
}

@end
