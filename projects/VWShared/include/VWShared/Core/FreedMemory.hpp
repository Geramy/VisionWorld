#pragma once

namespace vw {

/// What becomes of memory that the program no longer needs.
class FreedMemory {
public:
    /// Gives large blocks back to the system as soon as they are free. Linux would keep up to
    /// 64 MB for each thread, as it raises its own limit with every large block that is freed.
    /// To be called before there are threads. Does nothing elsewhere.
    static void goes_back();
};

}  // namespace vw
