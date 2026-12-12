#pragma once

#import <Foundation/Foundation.h>

#include <string>

namespace vw::client {

/// Text for the app. Empty when it is not well-formed, as it may come from elsewhere.
inline NSString* _Nonnull app_text(const std::string& text) {
    NSString* result = @(text.c_str());
    return result != nil ? result : @"";
}

/// Text from the app. Empty when it is no text, such as half an emoji.
inline std::string text_from(NSString* _Nullable text) {
    const char* bytes = text.UTF8String;
    return bytes != nullptr ? bytes : "";
}

}  // namespace vw::client
