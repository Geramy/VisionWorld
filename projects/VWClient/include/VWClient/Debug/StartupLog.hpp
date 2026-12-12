#pragma once

#include <string_view>

namespace vw::client {

/// Writes down what happens while the app starts and connects, in startup.log in
/// the app's Documents folder. A headset is hard to watch from outside.
class StartupLog {
public:
    /// Any thread may call this. Each line is on disk when it returns.
    static void write(std::string_view line);
};

}  // namespace vw::client
