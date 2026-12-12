#pragma once

#include <VWShared/Chat/Message.hpp>
#include <VWShared/Core/Ids.hpp>

#include <vector>

namespace vw::land {

/// A message to a friend or a group, and all who shall read it.
struct Letter {
    chat::Message message;
    std::vector<PersonId> readers;
};

}  // namespace vw::land
