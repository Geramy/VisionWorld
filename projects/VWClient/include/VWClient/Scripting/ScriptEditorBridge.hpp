#pragma once

#import <VWClient/Scripting/ScriptEditor.h>
#include <VWClientCore/Scripting/ScriptLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWScriptEditor ()
- (instancetype)initWithLink:(std::shared_ptr<vw::client::ScriptLink>)link;
@end

NS_ASSUME_NONNULL_END
