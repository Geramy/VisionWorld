#pragma once

#import <VWClient/App/WorldEngine.h>

#include <VWClient/App/ServerSetting.hpp>
#include <VWClient/Debug/MeterNews.hpp>
#include <VWClient/Input/EyeLeveling.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Menu/MenuLink.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Options/OptionsHelper.hpp>
#include <VWClient/Sign/SignPicture.hpp>
#include <VWClientCore/Import/PreviewLink.hpp>
#include <VWClientCore/Land/LandAhead.hpp>
#include <VWClientCore/Scripting/ScriptLink.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <atomic>
#include <memory>
#include <string>

namespace vw::client {

/// What the app and the drawing thread share during one visit to the world.
struct Visit {
    std::uint64_t number = 0;
    ServerSetting::Door door;
    std::string name;
    std::shared_ptr<std::atomic<ConnectionReport>> report =
        std::make_shared<std::atomic<ConnectionReport>>();
    std::shared_ptr<TravelLink> travels = std::make_shared<TravelLink>();
    std::shared_ptr<LatestValue<bool>> companion_wish = std::make_shared<LatestValue<bool>>();
    std::shared_ptr<FriendsLink> friends = std::make_shared<FriendsLink>();
    std::shared_ptr<InventoryLink> inventory = std::make_shared<InventoryLink>();
    std::shared_ptr<RightsLink> rights = std::make_shared<RightsLink>();
    std::shared_ptr<ScriptLink> scripts = std::make_shared<ScriptLink>();
    std::shared_ptr<PreviewLink> previews = std::make_shared<PreviewLink>();
    /// The same in every visit.
    std::shared_ptr<FileLink> files;
    /// The same in every visit.
    std::shared_ptr<ChatLink> chat;
    /// The same in every visit.
    std::shared_ptr<LookLink> looks;
    /// The same in every visit.
    std::shared_ptr<AwayLink> away;
    /// The same in every visit.
    std::shared_ptr<const LandAhead> land;
    HandReader hands;
    std::shared_ptr<EyeLevel> eye_level =
        std::make_shared<EyeLevel>(avatar::Skeleton::kEyeHeightMetres);
    std::shared_ptr<SignNews> sign = std::make_shared<SignNews>();
    std::shared_ptr<MeterNews> meter = std::make_shared<MeterNews>();
    /// Null before the first visit has begun.
    std::shared_ptr<OptionsHelper> options;
};

}  // namespace vw::client

/// For the engines of the devices.
@interface VWWorldEngine (Visits)

/// Call it when the world opens, on any thread.
- (std::shared_ptr<vw::client::Visit>)beginVisit;
/// The one that began last. Any thread may ask.
- (std::shared_ptr<vw::client::Visit>)visit;
@property(readonly) const vw::client::MenuLink& menu;

@end
