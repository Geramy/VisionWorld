#pragma once

#include <atomic>

namespace vw::client {

/// What the player must know while their pictures are measured, as the world goes dark then.
/// The drawing thread writes it, and the main thread shows it. Null when there is nothing.
struct MeterNews {
    std::atomic<const char*> words = nullptr;
};

}  // namespace vw::client
