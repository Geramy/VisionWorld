#import <VWClient/Import/ImportBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Import/PreviewFile.hpp>

#import <Metal/Metal.h>

#include <format>
#include <mutex>
#include <numbers>
#include <optional>
#include <utility>

using vw::client::PreviewLink;

@implementation VWImport {
    /// One file after the other, so that two large ones are never in memory at once.
    dispatch_queue_t _queue;
    std::mutex _mutex;
    std::shared_ptr<PreviewLink> _nextLink;
    std::shared_ptr<PreviewLink> _link;

    VWImportStage _stage;
    std::string _name;
    std::string _problem;
    std::optional<vw::client::PreviewModel> _model;
    PreviewLink::Report _report;
    std::uint32_t _number;
    BOOL _hasNews;
}

- (instancetype)init {
    if (self = [super init]) {
        _queue = dispatch_queue_create("Import", DISPATCH_QUEUE_SERIAL);
        dispatch_set_target_queue(_queue, dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0));
    }
    return self;
}

- (void)showIn:(std::shared_ptr<PreviewLink>)link {
    const std::scoped_lock lock{_mutex};
    _nextLink = std::move(link);
}

- (void)open:(NSURL*)file {
    [self takeAway];
    _stage = VWImportStageFetching;
    _name = vw::client::text_from(file.lastPathComponent.stringByDeletingPathExtension);
    _hasNews = YES;
    const auto number = _number;
    __weak VWImport* weakSelf = self;
    dispatch_async(_queue, ^{
        auto reading = std::make_shared<vw::client::PreviewFile::Reading>(
            vw::client::PreviewFile::read(file, MTLCreateSystemDefaultDevice(), [=] {
                dispatch_async(dispatch_get_main_queue(), ^{
                    [weakSelf arrived:number];
                });
            }));
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf finish:number with:*reading];
        });
    });
}

- (void)arrived:(std::uint32_t)number {
    if (number == _number && _stage == VWImportStageFetching) {
        _stage = VWImportStageReading;
    }
}

- (void)finish:(std::uint32_t)number with:(vw::client::PreviewFile::Reading&)reading {
    if (number != _number) {
        return;
    }
    if (!reading.problem.empty()) {
        _stage = VWImportStageFailed;
        _problem = std::move(reading.problem);
        vw::client::StartupLog::write(std::format("A file cannot be shown: {}", _problem));
        return;
    }
    _stage = VWImportStageShown;
    _model = std::move(reading.model);
    _model->number = number;
    _report = {.number = number, .scale = _model->scale};
    [self tend];
    [self publish];
    vw::client::StartupLog::write(std::format("A file can be shown: {} triangles, {} pictures",
                                              _model->facts.triangles, _model->facts.pictures));
}

- (void)takeAway {
    ++_number;
    _stage = VWImportStageNothing;
    _name.clear();
    _problem.clear();
    _hasNews = NO;
    if (std::exchange(_model, std::nullopt)) {
        [self publish];
    }
}

- (void)publish {
    if (_link) {
        _link->models.publish(_model);
        [self post:PreviewLink::DragFor{static_cast<vw::client::PreviewDrag>(_drag)}];
    }
}

- (void)tend {
    auto next = std::shared_ptr<PreviewLink>{};
    {
        const std::scoped_lock lock{_mutex};
        next = std::exchange(_nextLink, nullptr);
    }
    if (next) {
        // A new visit. What was shown in the last one comes along.
        _link = std::move(next);
        if (_model) {
            [self publish];
        }
    }
    if (const auto* report = _link ? _link->reports.take() : nullptr) {
        // Older news may still be about the file before.
        _report = report->number == _number ? *report : _report;
    }
}

- (VWImportView*)view {
    [self tend];
    return _model ? [[VWImportView alloc] initWithFacts:_model->facts report:_report]
                  : [[VWImportView alloc] initWithStage:_stage name:_name problem:_problem];
}

- (BOOL)takeNews {
    return std::exchange(_hasNews, NO);
}

- (void)post:(const PreviewLink::Step&)step {
    if (_link) {
        static_cast<void>(_link->steps.post(step));
    }
}

- (void)setDrag:(VWImportDrag)drag {
    static_assert(static_cast<int>(vw::client::PreviewDrag::Turn) == VWImportDragTurn &&
                  static_cast<int>(vw::client::PreviewDrag::Size) == VWImportDragSize);
    _drag = drag;
    [self post:PreviewLink::DragFor{static_cast<vw::client::PreviewDrag>(drag)}];
}

- (void)turnBy:(float)degrees {
    [self post:PreviewLink::TurnBy{degrees * std::numbers::pi_v<float> / 180.0F}];
}

- (void)setMetres:(float)metres {
    [self post:PreviewLink::ScaleTo{metres}];
}

- (void)standUp {
    [self post:PreviewLink::StandUp{}];
}

- (void)bringHere {
    [self post:PreviewLink::ComeHere{}];
}

@end
