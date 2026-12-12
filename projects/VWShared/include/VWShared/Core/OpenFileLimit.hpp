#pragma once

namespace vw {

/// How many files and sockets the program may have open. macOS starts programs
/// with 256, too few for a full server or a crowd of bots.
class OpenFileLimit {
public:
    /// Asks for as many as the system allows.
    static void raise();
};

}  // namespace vw
