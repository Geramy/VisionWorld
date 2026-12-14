#pragma once

#include <VWVoice/Exchange/SampleRing.hpp>

namespace vw::voice {

/// Routes only the input node. Speaker output never enters either microphone queue.
struct PrivateMicrophone {
    enum class Route { World, Quiet, Listen };
    std::atomic<Route> route{Route::World};
    SampleRing samples;

    void hear(SampleRing& world, std::span<const float> input) {
        switch (route.load()) {
            case Route::World: world.write(input); break;
            case Route::Listen: samples.write(input); break;
            case Route::Quiet: break;
        }
    }
};

}  // namespace vw::voice
