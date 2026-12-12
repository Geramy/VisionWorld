#import <VWClient/App/ClientEngine.h>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/ServerSetting.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Friends/FriendsBridge.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Options/MakeOptionPage.hpp>
#include <VWClient/Options/OptionsLink.hpp>
#include <VWClient/Render/FrameLoop.hpp>
#include <VWClient/Sign/SignPainter.hpp>
#include <VWClientCore/Names/DisplayName.hpp>
#include <VWClientCore/Net/TroubleWatch.hpp>
#include <VWClientCore/Options/TravelOptions.hpp>
#include <VWClientCore/World/TravelWords.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <memory>

#if !__has_feature(objc_arc)
#error "Without automatic reference counting the app leaks memory in every frame."
#endif

using Report = std::atomic<vw::client::ConnectionReport>;

namespace {

vw::client::LinkHealth health_of(vw::client::ConnectionState state) {
    switch (state) {
        case vw::client::ConnectionState::NoServer:
        case vw::client::ConnectionState::Connected:
            return vw::client::LinkHealth::Fine;
        case vw::client::ConnectionState::Connecting:
            return vw::client::LinkHealth::Waiting;
        default:
            return vw::client::LinkHealth::Broken;
    }
}

}  // namespace

@implementation VWClientEngine {
    /// Stays between visits, as finding the server may take long.
    vw::client::ServerSetting::Door _door;
    /// Each visit gets its own, so one that is still ending does not mix with the next.
    std::shared_ptr<Report> _report;
    std::shared_ptr<vw::client::HandReader> _hands;
    std::shared_ptr<vw::client::EyeLevel> _eye_level;
    std::shared_ptr<vw::client::SignNews> _sign_news;
    std::shared_ptr<vw::client::TravelLink> _travels;
    std::shared_ptr<vw::client::FriendsLink> _friends;
    std::shared_ptr<const vw::client::SignPicture> _sign;
    vw::client::TroubleWatch _trouble;
    vw::client::MenuLink _menu;
    std::shared_ptr<vw::client::OptionsLink> _options;
    void (^_onOptions)(VWOptionPage*);
}

- (instancetype)init {
    if (self = [super init]) {
        _door = vw::client::ServerSetting::door();
        _report = std::make_shared<Report>();
        _hands = std::make_shared<vw::client::HandReader>();
        _eye_level = std::make_shared<vw::client::EyeLevel>(
            vw::avatar::Skeleton::kEyeHeightMetres);
        _sign_news = std::make_shared<vw::client::SignNews>();
        _travels = std::make_shared<vw::client::TravelLink>();
        _friends = std::make_shared<vw::client::FriendsLink>();
    }
    return self;
}

- (BOOL)runInLayer:(cp_layer_renderer_t)layer {
    const auto report = std::make_shared<Report>();
    const auto hands = std::make_shared<vw::client::HandReader>();
    const auto eye_level = std::make_shared<vw::client::EyeLevel>(
            vw::avatar::Skeleton::kEyeHeightMetres);
    const auto sign_news = std::make_shared<vw::client::SignNews>();
    const auto travels = std::make_shared<vw::client::TravelLink>();
    const auto friends = std::make_shared<vw::client::FriendsLink>();
    const auto options = std::make_shared<vw::client::OptionsLink>();
    vw::client::TravelOptions::add(options->options, [travels](const vw::client::Target& target) {
        // A block would keep a mere reference to the target.
        const auto destination = target.player != vw::PlayerId{}
                                     ? vw::client::TravelLink::Destination{target.player}
                                     : vw::client::TravelLink::Destination{target.place};
        dispatch_async(dispatch_get_main_queue(), ^{
          travels->travel_to(destination);
        });
    });
    const auto on_options = _onOptions;
    options->on_page = [on_options](const vw::client::OptionPage& page) {
        VWOptionPage* asked = vw::client::make_option_page(page);
        dispatch_async(dispatch_get_main_queue(), ^{
          on_options(asked);
        });
    };
    @synchronized(self) {
        _options = options;
        _report = report;
        _friends = friends;
        _hands = hands;
        _eye_level = eye_level;
        _sign_news = sign_news;
        _travels = travels;
        _sign_news->publish(_sign);
    }
    const auto name = vw::client::DisplayName::from(
            vw::client::text_from([NSUserDefaults.standardUserDefaults stringForKey:@"DisplayName"]));
    vw::client::WorldConnection connection{_door, name, report, travels, friends};
    return vw::client::FrameLoop{layer,      *hands, *eye_level, connection,
                                 *sign_news, _menu,  *options}
        .run();
}

- (void)onOptions:(void (^)(VWOptionPage*))action {
    _onOptions = action;
}

- (void)showOptions:(CGImageRef)picture page:(VWOptionPage*)page {
    auto painted = vw::client::SignPainter::paint(picture, 0.0F);
    @synchronized(self) {
        _options->pictures.publish({page.number, std::move(painted)});
    }
}

- (void)setMyHeight {
    @synchronized(self) {
        _eye_level->measure_again();
    }
}

+ (NSString*)nameOthersSeeFor:(NSString*)typed {
    return vw::client::app_text(
            vw::client::DisplayName::from(vw::client::text_from(typed)));
}

+ (void)log:(NSString*)line {
    vw::client::StartupLog::write(line.UTF8String);
}

- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
  lookingFrom:(simd_float3)eyes
        along:(simd_float3)gaze
      seconds:(NSTimeInterval)seconds {
    static_assert(static_cast<int>(vw::client::Hand::Left) == VWHandLeft &&
                  static_cast<int>(vw::client::Hand::Right) == VWHandRight);
    std::optional<vw::client::Ray> ray;
    if (simd_length(gaze) > 0.0F) {
        const auto ahead = simd_normalize(gaze);
        ray = {{eyes.x, eyes.y, eyes.z}, {ahead.x, ahead.y, ahead.z}};
    }
    @synchronized(self) {
        _hands->pinch({.id = pinch,
                       .hand = static_cast<vw::client::Hand>(hand),
                       .is_held = static_cast<bool>(isHeld),
                       .seconds = seconds,
                       .x = position.x,
                       .y = position.y,
                       .z = position.z,
                       .ray = ray});
    }
}

- (BOOL)isConnected {
    return [self report].state == vw::client::ConnectionState::Connected;
}

- (NSInteger)othersNearby {
    return [self report].others_in_view;
}

- (VWFriends*)friends {
    @synchronized(self) {
        return [[VWFriends alloc] initWithLink:_friends travels:_travels];
    }
}

- (void)countWhatWaits {
    @synchronized(self) {
        _menu.counts.set("friends",
                         static_cast<std::uint32_t>(_friends->view()->friends.request_count()));
    }
}

- (void)setMenuPages:(NSArray<NSString*>*)pages {
    _menu.pages.clear();
    for (NSString* page in pages) {
        _menu.pages.emplace_back(page.UTF8String);
    }
}

- (void)onMenuAsked:(void (^)(NSString*))action {
    _menu.on_asked = [action](std::string_view page) { action(@(std::string{page}.c_str())); };
}

- (void)setIsMenuOpen:(BOOL)isMenuOpen {
    _menu.is_open = isMenuOpen;
}

- (BOOL)isMenuOpen {
    return _menu.is_open;
}

- (nullable NSString*)troubleInWorld:(BOOL)isInWorld {
    if (!isInWorld) {
        _trouble = {};
        return nil;
    }
    const auto report = [self report];
    const auto now = NSProcessInfo.processInfo.systemUptime;
    const bool is_worth_telling = _trouble.is_worth_telling(health_of(report.state), now);
    return is_worth_telling ? @(report.in_words().c_str()) : nil;
}

- (nullable NSString*)takeNotice {
    std::shared_ptr<vw::client::TravelLink> travels;
    @synchronized(self) {
        travels = _travels;
    }
    const auto answer = travels->take_answer();
    const auto words = answer ? vw::client::why_not(*answer) : std::string_view{};
    return words.empty() ? nil : @(std::string{words}.c_str());
}

- (void)showSign:(CGImageRef)picture metresWide:(float)metres {
    auto sign = vw::client::SignPainter::paint(picture, metres);
    @synchronized(self) {
        _sign = std::move(sign);
        _sign_news->publish(_sign);
    }
}

- (NSString*)connectionText {
    return @([self report].in_words().c_str());
}

- (vw::client::ConnectionReport)report {
    @synchronized(self) {
        return _report->load();
    }
}

@end
