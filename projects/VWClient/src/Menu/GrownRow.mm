#include <VWClient/Menu/GrownRowBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClientCore/Hud/RowPlane.hpp>
#include <VWClientCore/Hud/RowReach.hpp>
#include <VWClientCore/Menu/VolumeKeeper.hpp>

#import <QuartzCore/QuartzCore.h>

#include <cmath>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>


namespace {

NSString* const kSetting = @"GrownRow";
NSString* const kAtSides = @"ButtonsAtSides";
constexpr float kGrowth = 1.8F;
/// The sine of 45 degrees.
constexpr float kSteep = 0.7F;

enum class State { Unknown, Inside, Outside };

vw::avatar::Vector3 moved(const simd_float4x4& to, simd_float4 from) {
    const auto there = simd_mul(to, from);
    return {there.x, there.y, there.z};
}

simd_float3 vector(const vw::avatar::Vector3& v) {
    return {v.x, v.y, v.z};
}

vw::wire::Vec3 moved(const simd_float4x4& to, const vw::wire::Vec3& from, float w) {
    const auto there = moved(to, simd_float4{from.x(), from.y(), from.z(), w});
    return {there.x, there.y, there.z};
}

}  // namespace

@interface VWGrownButton ()
- (instancetype)initWithButton:(const vw::client::GrownRowLink::Button&)button
                          spot:(const vw::client::RowPlane::Spot&)spot;
- (BOOL)shows:(const vw::client::GrownRowLink::Button&)button
         spot:(const vw::client::RowPlane::Spot&)spot;
@end

@implementation VWGrownButton {
    std::string_view _wantedPage;
}

- (instancetype)initWithButton:(const vw::client::GrownRowLink::Button&)button
                          spot:(const vw::client::RowPlane::Spot&)spot {
    if (self = [super init]) {
        _wantedPage = button.page;
        _symbol = vw::client::app_text(std::string{button.symbol});
        _page = vw::client::app_text(std::string{button.page});
        _count = button.count;
        _place = {spot.right, -spot.up};
    }
    return self;
}

- (BOOL)shows:(const vw::client::GrownRowLink::Button&)button
         spot:(const vw::client::RowPlane::Spot&)spot {
    constexpr auto kSeen = 0.0005;
    return _wantedPage == button.page && _count == button.count &&
           std::abs(_place.x - spot.right) < kSeen && std::abs(_place.y + spot.up) < kSeen;
}

@end

@implementation VWGrownRow {
    std::shared_ptr<vw::client::GrownRowLink> _link;
    vw::client::GrownRowLink::Row _row;
    vw::client::RowReach _reach;
    vw::client::VolumeKeeper _keeper;
    State _state;
    BOOL _isTooLow;
}

+ (BOOL)isOffered {
#ifdef VW_DEVELOPMENT
    return YES;
#else
    return NO;
#endif
}

+ (CGFloat)growth {
    return kGrowth;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::GrownRowLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        [NSUserDefaults.standardUserDefaults registerDefaults:@{kSetting : @(VWGrownRow.isOffered)}];
        _place = matrix_identity_float4x4;
        _buttons = @[];
    }
    return self;
}

- (VWWindowStep)nextInWorld:(BOOL)isInWorld hasVolume:(BOOL)hasVolume now:(NSTimeInterval)now {
    NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
    const bool is_on = VWGrownRow.isOffered && [settings boolForKey:kSetting] &&
                       ![settings boolForKey:kAtSides];
    _link->is_on = is_on && isInWorld;
    if (!hasVolume) {
        _state = State::Unknown;
    }
    const auto step = _keeper.next({.is_wanted = _link->is_on,
                                    .has_volume = static_cast<bool>(hasVolume),
                                    .is_useful = _state != State::Outside || _isTooLow},
                                   now);
    if (step != vw::client::WindowStep::None) {
        vw::client::StartupLog::write(step == vw::client::WindowStep::Open
                                          ? "Opening the volume of the grown row"
                                          : "Closing the volume of the grown row");
    }
    return static_cast<VWWindowStep>(step);
}

- (BOOL)hangInVolume:(simd_float4x4)volumeFromRoom halfSize:(simd_float3)halfSize {
    if (const auto* news = _link->row.take()) {
        _row = *news;
    }
    if (!_link->is_on || _row.buttons.empty()) {
        return NO;
    }
    volumeFromRoom.columns[3] -=
        volumeFromRoom.columns[1] * vw::client::HeadTracker::kMissingEyeHeight;
    std::vector<vw::client::RoundTarget> discs;
    for (const auto& button : _row.buttons) {
        discs.push_back({moved(volumeFromRoom, button.disc.centre, 1),
                         moved(volumeFromRoom, button.disc.right, 0),
                         moved(volumeFromRoom, button.disc.up, 0)});
    }
    const auto eye = moved(volumeFromRoom, simd_float4{_row.eye.x, _row.eye.y, _row.eye.z, 1});
    const auto row = vw::client::RowPlane::of(eye, discs);
    auto grown = row;
    for (auto& spot : grown.spots) {
        spot.right *= kGrowth;
    }
    const auto metres = _reach.metres(eye, grown, {halfSize.x, halfSize.y, halfSize.z});
    // Below the floor, where a new volume would not reach either.
    _isTooLow = row.ahead.y < -kSteep;
    [self note:metres eye:eye halfSize:halfSize];
    if (!metres) {
        return NO;
    }
    const auto at = vector(eye) + vector(row.ahead) * *metres;
    _place = {simd_make_float4(vector(row.right) * *metres, 0),
              simd_make_float4(vector(row.up) * *metres, 0),
              simd_make_float4(-vector(row.ahead) * *metres, 0), simd_make_float4(at, 1)};
    [self showButtonsAt:row.spots];
    constexpr double kSecondsToNext = 0.25;
    _link->hangs_until = CACurrentMediaTime() + kSecondsToNext;
    return YES;
}

/// Writes down when the row begins and ceases to fit, as no simulator shows what a headset does.
- (void)note:(std::optional<float>)metres
         eye:(const vw::avatar::Vector3&)eye
    halfSize:(simd_float3)halfSize {
    const auto state = metres ? State::Inside : State::Outside;
    if (std::exchange(_state, state) == state) {
        return;
    }
    if (!metres) {
        _link->hangs_until = 0.0;
    }
    const auto what = metres ? std::format("The grown row hangs {:.2f} m away", *metres)
                             : std::string{"The grown row does not fit into its volume"};
    vw::client::StartupLog::write(std::format(
        "{}; the eyes are {:.2f} m above its floor, {:.2f} m from its back and {:.2f} m from its left "
        "side, of {:.2f} m, {:.2f} m and {:.2f} m", what, eye.y + halfSize.y, eye.z + halfSize.z,
        eye.x + halfSize.x, 2 * halfSize.y, 2 * halfSize.z, 2 * halfSize.x));
}

- (void)showButtonsAt:(const std::vector<vw::client::RowPlane::Spot>&)spots {
    auto isSame = _buttons.count == spots.size();
    for (std::size_t i = 0; isSame && i < spots.size(); ++i) {
        isSame = [_buttons[i] shows:_row.buttons[i] spot:spots[i]];
    }
    if (isSame) {
        return;
    }
    NSMutableArray<VWGrownButton*>* buttons = [NSMutableArray arrayWithCapacity:spots.size()];
    for (std::size_t i = 0; i < spots.size(); ++i) {
        [buttons addObject:[[VWGrownButton alloc] initWithButton:_row.buttons[i] spot:spots[i]]];
    }
    _buttons = [buttons copy];
}

@end
