#include <VWClient/Debug/StartupLog.hpp>

#include <cstdio>

namespace vw::client {

/// The app writes a file in its own folder. On a Mac that would be the folder of the
/// person who runs this, so here it only prints.
void StartupLog::write(std::string_view line) {
    std::fprintf(stderr, "%.*s\n", static_cast<int>(line.size()), line.data());
}

}  // namespace vw::client
