#include <VWServer/Chat/ChatLimit.hpp>

#include <cstdint>
#include <string>

namespace vw::server {

bool ChatLimit::allows(PersonId person, TimePoint now) {
    const auto who = std::to_string(static_cast<std::uint64_t>(person));
    return short_.allows(who, now) && long_.allows(who, now);
}

}  // namespace vw::server
