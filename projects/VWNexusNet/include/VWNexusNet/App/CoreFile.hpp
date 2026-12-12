#pragma once

namespace vw::nexus {

/// What the system writes of a program's memory when it crashes.
class CoreFile {
public:
    /// For a program that has a secret key in its memory. There is no core file then,
    /// and on Linux no other program of the same user can look into the memory. Throws
    /// std::runtime_error when the system refuses.
    static void forbid();
};

}  // namespace vw::nexus
