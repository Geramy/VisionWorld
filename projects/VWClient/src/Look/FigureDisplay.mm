#include <VWClient/Look/FigureDisplayBridge.hpp>

#include <VWClient/Look/FigureStage.hpp>
#import <VWClient/View/DrawingThread.h>

#include <atomic>
#include <utility>

@implementation VWFigureDisplay {
    std::shared_ptr<std::atomic<bool>> _showsFace;
    VWDrawingThread* _drawing;
}

- (instancetype)initWithLayer:(CAMetalLayer*)layer room:(std::shared_ptr<vw::client::DressingRoom>)room {
    if (self = [super init]) {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        layer.device = device;
        layer.pixelFormat = vw::client::ScreenPicture::kFormats.color;
        layer.opaque = NO;
        const auto shows_face = std::make_shared<std::atomic<bool>>(false);
        _showsFace = shows_face;
        _drawing = [[VWDrawingThread alloc] initWithLayer:layer painter:^{
            auto stage = std::make_shared<vw::client::FigureStage>(device, [device newDefaultLibrary], room);
            return ^(id<CAMetalDrawable> drawable, CFTimeInterval shown_at) {
                using Part = vw::client::FigureCamera::Part;
                stage->draw(drawable, shown_at, *shows_face ? Part::Face : Part::Body);
            };
        }];
    }
    return self;
}

- (BOOL)showsFace {
    return *_showsFace;
}

- (void)setShowsFace:(BOOL)showsFace {
    *_showsFace = showsFace;
}

- (void)finish {
    [_drawing finish];
    _drawing = nil;
}

- (void)dealloc {
    [_drawing finish];
}

@end
