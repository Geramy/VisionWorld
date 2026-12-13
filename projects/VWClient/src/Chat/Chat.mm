#include <VWClient/Chat/ChatBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClientCore/Chat/ChatWords.hpp>

#include <set>
#include <utility>

namespace {

NSString* const kMuted = @"MutedPeople";
NSString* const kShowsRudeWords = @"ShowRudeWords";

static_assert(static_cast<int>(vw::chat::ReportReason::Insults) == VWReportReasonInsults &&
              static_cast<int>(vw::chat::ReportReason::Behaviour) == VWReportReasonBehaviour);

vw::chat::Audience audience_of(VWAudience audience) {
    switch (audience.kind) {
        case VWAudienceKindFriend:
            return vw::PersonId{audience.number};
        case VWAudienceKindGroup:
            return vw::GroupId{audience.number};
        case VWAudienceKindNearby:
            break;
    }
    return vw::chat::Nearby{};
}

}  // namespace

@implementation VWChatLine

- (instancetype)initWithLine:(const vw::client::ChatLine&)line covered:(BOOL)is_covered {
    if (self = [super init]) {
        _number = line.number;
        _from = static_cast<VWPersonNumber>(line.from.value_or(vw::PersonId{}));
        _name = vw::client::app_text(line.name);
        _text = vw::client::app_text(line.text);
        _coveredText = is_covered && line.from && line.covered != line.text
                           ? vw::client::app_text(line.covered)
                           : nil;
        _sentAt = line.sent_at_ms == 0
                      ? nil
                      : [NSDate dateWithTimeIntervalSince1970:static_cast<double>(line.sent_at_ms) /
                                                              1000.0];
        _problem = line.is_lost ? @(vw::client::ChatWords::kLost)
                   : line.refusal
                       ? vw::client::app_text(vw::client::ChatWords::about(*line.refusal))
                       : nil;
    }
    return self;
}

@end

@implementation VWChat {
    std::shared_ptr<vw::client::ChatLink> _link;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::ChatLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        [self tellLogWhoIsMuted];
        _link->cover_rude_words(self.coversRudeWords);
    }
    return self;
}

- (NSArray<VWChatLine*>*)linesWith:(VWAudience)audience {
    const auto lines = _link->with_log(
        [&](vw::client::ChatLog& log) { return log.lines(audience_of(audience)); });
    NSMutableArray* all = [NSMutableArray array];
    for (const auto& line : lines) {
        [all addObject:[[VWChatLine alloc] initWithLine:line
                                             covered:_link->covers_rude_words()]];
    }
    return all;
}

- (BOOL)write:(NSString*)text to:(VWAudience)audience {
    const char* typed = text.UTF8String;
    return typed != nullptr && _link->write(audience_of(audience), typed);
}

- (void)onTurningTo:(void (^)(VWPersonNumber))action {
    _link->on_turning_to([action](vw::PersonId person) {
        const auto number = static_cast<VWPersonNumber>(person);
        dispatch_async(dispatch_get_main_queue(), ^{
          action(number);
        });
    });
}

- (void)onReporting:(void (^)(VWPersonNumber, NSString*, VWThingNumber))action {
    _link->on_reporting([action](const vw::client::ChatLink::Suspect& suspect) {
        const auto number = static_cast<VWPersonNumber>(suspect.person);
        NSString* shown = vw::client::app_text(suspect.name);
        const auto thing = static_cast<VWThingNumber>(suspect.thing);
        dispatch_async(dispatch_get_main_queue(), ^{
          action(number, shown, thing);
        });
    });
}

- (NSInteger)unread {
    return static_cast<NSInteger>(
        _link->with_log([](vw::client::ChatLog& log) { return log.unread(); }));
}

- (NSInteger)unreadWith:(VWAudience)audience {
    return static_cast<NSInteger>(_link->with_log(
        [&](vw::client::ChatLog& log) { return log.unread(audience_of(audience)); }));
}

- (void)readWith:(VWAudience)audience {
    _link->with_log([&](vw::client::ChatLog& log) { log.read(audience_of(audience)); });
}

- (NSArray<NSString*>*)evidenceAbout:(VWPersonNumber)person with:(VWAudience)audience {
    const auto report = _link->with_log([&](vw::client::ChatLog& log) {
        return log.report_about(vw::PersonId{person}, audience_of(audience),
                                vw::chat::ReportReason::Other);
    });
    NSMutableArray* all = [NSMutableArray array];
    for (const auto& message : report.messages) {
        [all addObject:vw::client::app_text(message.text)];
    }
    return all;
}

- (void)report:(VWPersonNumber)person
          with:(VWAudience)audience
        reason:(VWReportReason)reason {
    _link->report(vw::PersonId{person}, audience_of(audience),
                  static_cast<vw::chat::ReportReason>(reason));
}

- (void)reportThing:(VWThingNumber)thing
                 of:(VWPersonNumber)owner
             reason:(VWReportReason)reason {
    _link->report(vw::PersonId{owner}, vw::ThingId{thing},
                  static_cast<vw::chat::ReportReason>(reason));
}

- (nullable NSString*)takeReportAnswer {
    const auto answer = _link->take_report_answer();
    return answer ? vw::client::app_text(vw::client::ChatWords::about_report(*answer)) : nil;
}

- (BOOL)coversRudeWords {
    return ![NSUserDefaults.standardUserDefaults boolForKey:kShowsRudeWords];
}

- (void)setCoversRudeWords:(BOOL)isOn {
    [NSUserDefaults.standardUserDefaults setBool:!isOn forKey:kShowsRudeWords];
    _link->cover_rude_words(isOn);
}

- (BOOL)isMuted:(VWPersonNumber)person {
    return _link->with_log(
        [&](vw::client::ChatLog& log) { return log.is_muted(vw::PersonId{person}); });
}

- (void)mute:(VWPersonNumber)person isOn:(BOOL)isOn {
    auto* all = [NSMutableOrderedSet orderedSet];
    if (NSArray* known = [NSUserDefaults.standardUserDefaults arrayForKey:kMuted]) {
        [all addObjectsFromArray:known];
    }
    isOn ? [all addObject:@(person)] : [all removeObject:@(person)];
    [NSUserDefaults.standardUserDefaults setObject:all.array forKey:kMuted];
    [self tellLogWhoIsMuted];
}

- (void)forgetEverything {
    [NSUserDefaults.standardUserDefaults removeObjectForKey:kMuted];
    _link->with_log([](vw::client::ChatLog& log) { log = {}; });
}

- (void)tellLogWhoIsMuted {
    std::set<vw::PersonId> muted;
    for (id person in [NSUserDefaults.standardUserDefaults arrayForKey:kMuted]) {
        if ([person isKindOfClass:NSNumber.class]) {
            muted.insert(vw::PersonId{[person unsignedLongLongValue]});
        }
    }
    _link->with_log([&](vw::client::ChatLog& log) { log.mute(std::move(muted)); });
}

@end
