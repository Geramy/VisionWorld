#include <VWFrameTimes/Work/Instructions.hpp>

#include <libproc.h>
#include <unistd.h>

namespace vw::frame_times {

std::uint64_t Instructions::of_program() {
    rusage_info_v4 usage{};
    proc_pid_rusage(getpid(), RUSAGE_INFO_V4, reinterpret_cast<rusage_info_t*>(&usage));
    return usage.ri_instructions;
}

}  // namespace vw::frame_times
