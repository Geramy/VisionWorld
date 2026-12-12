#import <VWClient/Persona/PersonaProbe.h>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Persona/FaceSight.hpp>

#import <AVFoundation/AVFoundation.h>

#include <algorithm>
#include <array>
#include <format>
#include <mutex>
#include <string>
#include <utility>

namespace {

using vw::client::FaceSight;
using vw::client::StartupLog;

/// Looking for a face takes longer than a picture, so most are skipped.
constexpr std::size_t kPicturesPerLook = 6;
/// Nobody says which way up the pictures are, so each is tried until a face is found.
constexpr std::array kOrientations{kCGImagePropertyOrientationUp, kCGImagePropertyOrientationRight,
                                   kCGImagePropertyOrientationLeft, kCGImagePropertyOrientationDown};

struct Span {
    float low = 1e9F;
    float high = -1e9F;

    void add(float value) {
        low = std::min(low, value);
        high = std::max(high, value);
    }
    [[nodiscard]] std::string text() const {
        return high < low ? "unknown" : std::format("{:.3f} to {:.3f}", low, high);
    }
};

/// Since the last report.
struct Tally {
    std::size_t pictures = 0;
    std::size_t lost = 0;
    double longest_gap = 0.0;
    std::size_t wide = 0;
    std::size_t high = 0;
    std::size_t looks = 0;
    std::size_t faces = 0;
    double looking_seconds = 0.0;
    Span mouth;
    Span eyes;
    FaceSight last{};
};

void write(const std::string& line) {
    StartupLog::write("Persona test: " + line);
}

void write(const Tally& tally, double seconds, const std::string& moment) {
    write(std::format("{}, {:.0f} s: {} pictures of {}x{}, {:.1f} a second, {} lost, longest gap {:.0f} ms", moment,
                      seconds, tally.pictures, tally.wide, tally.high,
                      static_cast<double>(tally.pictures) / std::max(seconds, 0.1), tally.lost,
                      tally.longest_gap * 1000.0));
    if (tally.looks > 0) {
        write(std::format("{} faces in {} looks of {:.0f} ms, {} points; mouth open {}, eyes open {}, forehead "
                          "{:06X}, cheeks {:06X}",
                          tally.faces, tally.looks, tally.looking_seconds * 1000.0 / static_cast<double>(tally.looks),
                          tally.last.points, tally.mouth.text(), tally.eyes.text(), tally.last.forehead,
                          tally.last.cheeks));
    }
}

}  // namespace

@interface PersonaProbe () <AVCaptureVideoDataOutputSampleBufferDelegate>
@end

@implementation PersonaProbe {
    AVCaptureSession* _session;
    dispatch_queue_t _queue;
    NSMutableArray* _watches;
    std::mutex _mutex;
    Tally _tally;
    double _reported_at;
    // The rest belongs to the queue.
    double _last_at;
    std::size_t _until_look;
    std::size_t _orientation;
}

- (instancetype)init {
    if (self = [super init]) {
        _queue = dispatch_queue_create("Persona test", DISPATCH_QUEUE_SERIAL);
        _watches = [NSMutableArray array];
    }
    return self;
}

- (void)start:(void (^)(BOOL))done {
    write("asking for the camera");
    [AVCaptureDevice requestAccessForMediaType:AVMediaTypeVideo
                             completionHandler:^(BOOL isGranted) {
                               dispatch_async(self->_queue, ^{
                                 const bool is_running = isGranted && [self open];
                                 if (!isGranted) {
                                     write("the wearer declined");
                                 }
                                 dispatch_async(dispatch_get_main_queue(), ^{ done(is_running); });
                               });
                             }];
}

- (BOOL)open {
    AVCaptureDevice* camera = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo];
    NSError* error = nil;
    AVCaptureDeviceInput* input =
        camera == nil ? nil : [[AVCaptureDeviceInput alloc] initWithDevice:camera error:&error];
    _session = [[AVCaptureSession alloc] init];
    AVCaptureVideoDataOutput* output = [[AVCaptureVideoDataOutput alloc] init];
    if (input == nil || ![_session canAddInput:input] || ![_session canAddOutput:output]) {
        write(std::string{"no camera to use. "} + (error != nil ? error.localizedDescription.UTF8String : ""));
        return NO;
    }
    [_session beginConfiguration];
    [_session addInput:input];
    output.videoSettings = @{(id)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA)};
    output.alwaysDiscardsLateVideoFrames = YES;
    [output setSampleBufferDelegate:self queue:_queue];
    [_session addOutput:output];
    [_session commitConfiguration];
    [self watchSession];
    [_session startRunning];
    _reported_at = NSProcessInfo.processInfo.systemUptime;
    write(std::string{"started with "} + camera.localizedName.UTF8String + (_session.isRunning ? "" : ", not running"));
    return _session.isRunning;
}

- (void)watchSession {
    const auto watch = [&](NSNotificationName name, const char* words) {
        [_watches addObject:[NSNotificationCenter.defaultCenter
                                addObserverForName:name
                                            object:_session
                                             queue:nil
                                        usingBlock:^(NSNotification* news) {
                                          NSNumber* why = news.userInfo[AVCaptureSessionInterruptionReasonKey];
                                          NSError* error = news.userInfo[AVCaptureSessionErrorKey];
                                          write(std::format("{}, reason {}, {}", words, why.integerValue,
                                                            error == nil ? "no error"
                                                                         : error.localizedDescription.UTF8String));
                                        }]];
    };
    watch(AVCaptureSessionWasInterruptedNotification, "interrupted");
    watch(AVCaptureSessionInterruptionEndedNotification, "goes on");
    watch(AVCaptureSessionRuntimeErrorNotification, "broke off");
}

- (void)stop {
    for (id watch in _watches) {
        [NSNotificationCenter.defaultCenter removeObserver:watch];
    }
    [_watches removeAllObjects];
    dispatch_async(_queue, ^{
      [self->_session stopRunning];
      self->_session = nil;
      write("stopped");
    });
}

- (void)reportDuring:(NSString*)moment {
    const auto now = NSProcessInfo.processInfo.systemUptime;
    Tally tally;
    double seconds = 0.0;
    {
        const std::scoped_lock lock{_mutex};
        tally = std::exchange(_tally, {});
        seconds = now - std::exchange(_reported_at, now);
    }
    write(tally, seconds, moment.UTF8String);
}

- (void)captureOutput:(AVCaptureOutput*)output
    didOutputSampleBuffer:(CMSampleBufferRef)sample
           fromConnection:(AVCaptureConnection*)connection {
    CVPixelBufferRef picture = CMSampleBufferGetImageBuffer(sample);
    if (picture == nullptr) {
        return;
    }
    const auto at = CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(sample));
    {
        const std::scoped_lock lock{_mutex};
        ++_tally.pictures;
        _tally.longest_gap = std::max(_tally.longest_gap, _last_at > 0.0 ? at - _last_at : 0.0);
        _tally.wide = CVPixelBufferGetWidth(picture);
        _tally.high = CVPixelBufferGetHeight(picture);
    }
    _last_at = at;
    if (_until_look-- == 0) {
        _until_look = kPicturesPerLook;
        [self lookAt:picture];
    }
}

- (void)captureOutput:(AVCaptureOutput*)output
    didDropSampleBuffer:(CMSampleBufferRef)sample
         fromConnection:(AVCaptureConnection*)connection {
    const std::scoped_lock lock{_mutex};
    ++_tally.lost;
}

- (void)lookAt:(CVPixelBufferRef)picture {
    const auto began = NSProcessInfo.processInfo.systemUptime;
    const auto face = FaceSight::in(picture, kOrientations[_orientation]);
    if (!face) {
        _orientation = (_orientation + 1) % kOrientations.size();
    }
    const std::scoped_lock lock{_mutex};
    ++_tally.looks;
    _tally.looking_seconds += NSProcessInfo.processInfo.systemUptime - began;
    if (face) {
        ++_tally.faces;
        _tally.mouth.add(face->mouth_open);
        _tally.eyes.add(face->eyes_open);
        _tally.last = *face;
    }
}

@end
