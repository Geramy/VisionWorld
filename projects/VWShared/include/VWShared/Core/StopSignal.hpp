#pragma once

namespace vw {

/// Turns Ctrl-C and a polite kill into a flag, so a program can finish tidily.
class StopSignal {
public:
    static void listen();
    [[nodiscard]] static bool received();
};

}  // namespace vw
