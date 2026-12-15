#pragma once

#include <VWVoice/Exchange/SampleRing.hpp>

namespace vw::voice {

/// Routes only the input node. Speaker output never enters either microphone queue.
struct PrivateMicrophone {
    enum class Route { World, Quiet, Listen, ResumeWorld };
    std::atomic<Route> route{Route::World};
    SampleRing samples;

    /// Finish the old input callback before the world can hear the next one.
    template <typename StopDevice>
    void resume_world(StopDevice stop) {
        auto pending = Route::ResumeWorld;
        if (route == pending) {
            stop();
            route.compare_exchange_strong(pending, Route::World);
        }
    }

    void hear(SampleRing& world, std::span<const float> input) {
        switch (route.load()) {
            case Route::World: world.write(input); break;
            case Route::Listen: samples.write(input); break;
            case Route::ResumeWorld:
            case Route::Quiet: break;
        }
    }
};

}  // namespace vw::voice
