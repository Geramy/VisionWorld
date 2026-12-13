#include <VWClient/App/LaunchSetting.hpp>
#include <VWClient/Debug/PhysicsMeasure.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Timing/NearPhysics.hpp>

#include <pthread.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>

namespace vw::client {

void PhysicsMeasure::start_if_wanted() {
    static std::atomic_flag has_started;
    if (LaunchSetting::text("MeasurePhysics", "NO") != "YES" || has_started.test_and_set()) {
        return;
    }
    std::thread{[] {
        pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
        // The world has opened and everything near has arrived by then.
        std::this_thread::sleep_for(std::chrono::seconds{30});
        constexpr int kHalfAMinute = 1800;
        for (const std::uint32_t things : {1U, 50U, 300U}) {
            StartupLog::write(NearPhysics::measure(things, kHalfAMinute, true).line());
        }
    }}.detach();
}

}  // namespace vw::client
