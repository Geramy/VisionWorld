#import <VWClient/App/WorldEngine.h>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/ServerSetting.hpp>
#include <VWClient/App/Visit.hpp>
#include <VWClient/Chat/ChatBridge.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Friends/FriendsBridge.hpp>
#include <VWClient/Import/ImportBridge.hpp>
#include <VWClient/Inventory/InventoryBridge.hpp>
#include <VWClient/Look/AvatarEditorBridge.hpp>
#include <VWClient/Look/SavedLook.hpp>
#include <VWClient/Net/PathWatch.hpp>
#include <VWClient/Net/SleepWatch.hpp>
#include <VWClient/Options/MakeOptionPage.hpp>
#include <VWClient/Rights/RightsBridge.hpp>
#include <VWClient/Scripting/ScriptEditorBridge.hpp>
#include <VWClient/Sign/SignPainter.hpp>
#include <VWClient/Things/BuildingBridge.hpp>
#include <VWClient/Things/ObjectEditorBridge.hpp>
#include <VWClient/Voice/OwnEchoBridge.hpp>
#include <VWClient/Voice/VoiceButtonsBridge.hpp>
#include <VWClient/Welcome/FirstStepsGuideBridge.hpp>
#include <VWClientCore/Names/DisplayName.hpp>
#include <VWClientCore/Net/TroubleWatch.hpp>

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#if !__has_feature(objc_arc)
#error "Without automatic reference counting the app leaks memory in every frame."
#endif

@implementation VWWorldEngine {
    /// Stays between visits, as finding the server may take long.
    vw::client::ServerSetting::Door _door;
    /// Each visit gets its own, so one that is still ending does not mix with the next.
    std::shared_ptr<vw::client::Visit> _visit;
    std::shared_ptr<vw::client::ChatLink> _chat;
    std::shared_ptr<vw::client::LookLink> _looks;
    std::shared_ptr<vw::client::AwayLink> _away;
    std::optional<vw::client::SleepWatch> _sleeps;
    std::optional<vw::client::PathWatch> _paths;
    std::shared_ptr<const vw::client::LandAhead> _land;
    std::shared_ptr<const vw::client::SignPicture> _sign;
    vw::client::TroubleWatch _trouble;
    vw::client::MenuLink _menu;
    void (^_onOptions)(VWOptionPage*);
    void (^_onPageNeeded)(NSString*);
}

- (instancetype)init {
    if (self = [super init]) {
        _visit = std::make_shared<vw::client::Visit>();
        _chat = std::make_shared<vw::client::ChatLink>();
        _looks = std::make_shared<vw::client::LookLink>(vw::client::SavedLook::read(),
                                                         &vw::client::SavedLook::write);
        _away = std::make_shared<vw::client::AwayLink>();
        _land = std::make_shared<const vw::client::LandAhead>();
        __weak VWWorldEngine* weakSelf = self;
        _sleeps.emplace([weakSelf] { [weakSelf sleep]; }, [weakSelf] { [weakSelf wake]; });
        _paths.emplace([away = _away] { away->renew(); });
        _avatarEditor = [[VWAvatarEditor alloc] initWithRoom:_menu.dressing_room looks:_looks];
        _voice = [[VWVoiceButtons alloc] initWithLink:_menu.voice];
        _ownEcho = [[VWOwnEcho alloc] initWithLink:_menu.voice];
        _firstSteps = [[VWFirstStepsGuide alloc] initWithMetres:_menu.metres_walked];
        _importing = [[VWImport alloc] init];
    }
    return self;
}

- (std::shared_ptr<vw::client::Visit>)beginVisit {
    const auto visit = std::make_shared<vw::client::Visit>();
    visit->door = _door;
    visit->chat = _chat;
    visit->looks = _looks;
    visit->files = [_importing files];
    visit->away = _away;
    visit->land = _land;
    visit->name = vw::client::DisplayName::from(
        vw::client::text_from([NSUserDefaults.standardUserDefaults stringForKey:@"DisplayName"]));
    visit->options = vw::client::OptionsHelper::make(
        visit->travels, visit->friends, _chat, visit->rights,
        {.show_options = [show = _onOptions](const vw::client::OptionPage& page) {
             show(vw::client::make_option_page(page));
         },
         .open_page = [open = _onPageNeeded](const std::string& page) { open(@(page.c_str())); }});
    [_importing showIn:visit];
    @synchronized(self) {
        visit->number = _visit ? _visit->number + 1 : 1;
        _visit = visit;
        visit->sign->publish(_sign);
    }
    return visit;
}
- (std::shared_ptr<vw::client::Visit>)visit {
    @synchronized(self) {
        return _visit;
    }
}

- (const vw::client::MenuLink&)menu {
    return _menu;
}

- (void)onOptions:(void (^)(VWOptionPage*))action {
    _onOptions = action;
}

- (void)onPageNeeded:(void (^)(NSString*))action {
    _onPageNeeded = action;
}

- (void)nameCity:(NSString*)name {
    [self visit]->options->give_name(name.UTF8String);
}

- (VWBuilding*)building {
    return [[VWBuilding alloc] initWithOptions:[self visit]->options];
}

- (void)showOptions:(CGImageRef)picture page:(VWOptionPage*)page {
    [self visit]->options->link().pictures.publish({page.number, vw::client::SignPainter::paint(picture, 0.0F)});
}

- (void)setMyHeight {
    [self visit]->eye_level->measure_again();
}

+ (NSString*)nameOthersSeeFor:(NSString*)typed {
    return vw::client::app_text(vw::client::DisplayName::from(vw::client::text_from(typed)));
}

+ (void)log:(NSString*)line {
    vw::client::StartupLog::write(line.UTF8String);
}

- (BOOL)isConnected {
    return [self report].state == vw::client::ConnectionState::Connected;
}

- (NSInteger)othersNearby {
    return [self report].others_in_view;
}

- (VWFriends*)friends {
    const auto visit = [self visit];
    return [[VWFriends alloc] initWithLink:visit->friends travels:visit->travels];
}

- (VWInventory*)inventory {
    const auto visit = [self visit];
    return [[VWInventory alloc] initWithVisit:visit];
}

- (VWRights*)rights {
    const auto visit = [self visit];
    return [[VWRights alloc] initWithLink:visit->rights friends:visit->friends];
}
- (VWScriptEditor*)scriptEditor {
    const auto visit = [self visit];
    return [[VWScriptEditor alloc] initWithLink:visit ? visit->scripts : nullptr];
}
- (VWObjectEditor*)objectEditor {
    const auto visit = [self visit];
    auto link = visit && visit->options ? visit->options->link().object_edit : nullptr;
    return [[VWObjectEditor alloc] initWithLink:std::move(link)];
}

- (VWChat*)chat {
    return [[VWChat alloc] initWithLink:_chat];
}

- (void)countWhatWaits {
    const auto requests = [self visit]->friends->view()->friends.request_count();
    _menu.counts.set("friends", static_cast<std::uint32_t>(requests));
    _menu.counts.set("inventory", [self visit]->inventory->gift_count());
    _menu.counts.set("chat", static_cast<std::uint32_t>(self.chat.unread));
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

- (void)setIsMenuOpen:(BOOL)isMenuOpen { _menu.is_open = isMenuOpen; }

- (BOOL)isMenuOpen { return _menu.is_open; }

- (void)controllerInWorld:(VWControllerWorldCommand)command {
    static_cast<void>(_menu.controller.post(command));
}

- (nullable NSString*)troubleInWorld:(BOOL)isInWorld {
    if (!isInWorld) {
        _trouble = {};
        return nil;
    }
    const auto report = [self report];
    const auto now = NSProcessInfo.processInfo.systemUptime;
    return _trouble.is_worth_telling(report.health(), now) ? @(report.in_words().c_str()) : nil;
}

- (nullable NSString*)takeNotice {
    const auto visit = [self visit];
    auto words = visit->options ? visit->options->take_notice() : std::string{};
    if (words.empty()) {
        words = visit->hands.take_hint();
    }
    return words.empty() ? nil : @(words.c_str());
}

- (nullable NSString*)meterWords {
    const char* words = [self visit]->meter->words;
    return words == nullptr ? nil : @(words);
}

- (void)showSign:(CGImageRef)picture metresWide:(float)metres {
    auto sign = vw::client::SignPainter::paint(picture, metres);
    @synchronized(self) {
        _sign = std::move(sign);
        _visit->sign->publish(_sign);
    }
}

- (BOOL)findServer {
    _door = vw::client::ServerSetting::door();
    return _door.door != nullptr;
}

- (void)sleep {
    _menu.voice->has_left = true;
    _away->sleep(std::chrono::milliseconds{500});
    if (_door.door) { _door.door->sleep(); }
}
- (void)wake { _away->wake(); }
- (NSString*)connectionText { return @([self report].in_words().c_str()); }
- (vw::client::ConnectionReport)report { return [self visit]->report->load(); }
@end
