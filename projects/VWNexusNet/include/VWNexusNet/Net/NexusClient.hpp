#pragma once

#include <LemonadeNexusSDK/LemonadeNexusClient.hpp>

#include <memory>

namespace vw::nexus {

/// This device in the Nexus network. Every transport that plays through its
/// tunnel shares it, as a player may be connected to several servers, and be in
/// several groups, at a time.
using NexusClient = std::shared_ptr<lnsdk::LemonadeNexusClient>;

}  // namespace vw::nexus
