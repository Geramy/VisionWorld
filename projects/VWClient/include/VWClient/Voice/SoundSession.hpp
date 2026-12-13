#pragma once

#import <Foundation/Foundation.h>

#include <string>

namespace vw::client {

/// What the app asks of the system's sound as a whole. A Mac has nothing to ask.
struct SoundSession {
    /// Throws std::runtime_error when the system refuses, for example during a call.
    static void open(bool with_microphone);
    /// After the system took the sound away. Asks for nothing new.
    static void open_again();
    static void close();

    /// Where the sound goes and how long it takes.
    [[nodiscard]] static std::string in_words();

    /// Throws std::runtime_error when something was not done.
    static void check(BOOL was_done, NSError* error, const char* what);
};

}  // namespace vw::client
