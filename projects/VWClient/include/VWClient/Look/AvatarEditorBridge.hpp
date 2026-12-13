#pragma once

#import <VWClient/Look/AvatarEditor.h>

#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Look/LookLink.hpp>

#include <VWShared/Core/Sha256.hpp>

#include <memory>
#include <optional>

NS_ASSUME_NONNULL_BEGIN

@interface VWAvatarEditor (Bridge)
- (instancetype)initWithRoom:(std::shared_ptr<vw::client::DressingRoom>)room
                       looks:(std::shared_ptr<vw::client::LookLink>)looks;
/// What the figure wears now. Null while nobody is shown.
- (vw::client::LookLink::Look)shownLook;
/// Empty to take it off. A skin of SkinShelf.
- (void)wearPaintedSkin:(std::optional<vw::Sha256::Digest>)skin;
@end

NS_ASSUME_NONNULL_END
