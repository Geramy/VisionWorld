#pragma once

#include <memory>

namespace vw::server {

/// What keeps a world when its server stops.
template <typename Land, typename Mail, typename Inventories, typename Files>
struct WorldStores {
    std::shared_ptr<Land> land;
    std::shared_ptr<Mail> mail;
    std::shared_ptr<Inventories> inventories;
    std::shared_ptr<Files> files;
};

}  // namespace vw::server
