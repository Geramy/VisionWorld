#import <AppKit/AppKit.h>

#import "PlaygroundFilm.h"
#import "PlaygroundView.h"

namespace {

void open_window(PlaygroundScene* shown) {
    auto* app = NSApplication.sharedApplication;
    app.activationPolicy = NSApplicationActivationPolicyRegular;
    const auto frame = NSMakeRect(0, 0, 1280, 800);
    auto* window = [[NSWindow alloc]
        initWithContentRect:frame
                  styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                            NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable
                    backing:NSBackingStoreBuffered
                      defer:NO];
    window.title = @"Physics playground";
    auto* view = [[PlaygroundView alloc] initWithFrame:frame scene:shown];
    window.contentView = view;
    [window makeFirstResponder:view];
    [window center];
    [window makeKeyAndOrderFront:nil];
    [NSNotificationCenter.defaultCenter
        addObserverForName:NSWindowWillCloseNotification
                    object:window
                     queue:nil
                usingBlock:^(NSNotification*) { [NSApp terminate:nil]; }];
    [app activateIgnoringOtherApps:YES];
    [app run];
}

}  // namespace

/// vw_physics_playground [--scene towers|heap] [--film FOLDER SECONDS]
int main(int argc, const char* argv[]) {
    @autoreleasepool {
        NSString* scene = @"towers";
        NSString* folder = nil;
        double seconds = 0.0;
        for (int i = 1; i < argc; ++i) {
            auto* word = @(argv[i]);
            if ([word isEqual:@"--scene"] && i + 1 < argc) {
                scene = @(argv[++i]);
            } else if ([word isEqual:@"--film"] && i + 2 < argc) {
                folder = @(argv[++i]);
                seconds = @(argv[++i]).doubleValue;
            }
        }
        auto* shown = [[PlaygroundScene alloc] init];
        [shown start:scene];
        if (folder != nil) {
            return [PlaygroundFilm write:shown to:folder seconds:seconds] ? 0 : 1;
        }
        open_window(shown);
    }
    return 0;
}
