#import <VWClient/App/LemonMesh.h>

#ifdef VW_WITH_NEXUS
#include <VWClient/App/AppText.hpp>
#include <VWClient/Net/NexusDoor.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <nlohmann/json.hpp>

namespace {

using namespace vw;

struct Account {
    std::shared_ptr<client::NexusDoor::PersonalMesh> mesh = client::NexusDoor::personal_mesh();

    nexus::NexusClient client() const {
        if (!mesh) {
            throw std::runtime_error("Sign in to the world first");
        }
        return mesh->session.join();
    }

    nexus::NexusClient connection = client();
    std::string group = nexus::GroupLookup::owned_by(*connection, mesh->owner).value();

    std::vector<lnsdk::NetworkDevice> machines() const {
        const auto devices = connection->get_group_devices(group);
        if (!devices.ok) {
            throw std::runtime_error("Cannot read the devices of this player");
        }
        std::vector<lnsdk::NetworkDevice> result;
        for (const auto& device : devices.value) {
            if (device.is_inference && device.can_connect && !device.is_self) {
                result.push_back(device);
            }
        }
        return result;
    }
};

}  // namespace
#endif

@implementation VWLemonMesh

+ (NSString*)invitation {
#ifdef VW_WITH_NEXUS
    try {
        const Account account;
        const auto answer = account.connection->create_link_token(600, account.group,
                                                                  {"read", "connect_private"});
        if (answer.ok) {
            return vw::client::app_text(answer.value.at("code").get<std::string>());
        }
    } catch (const std::exception&) {
        return nil;
    }
#endif
    return nil;
}

+ (NSDictionary<NSString*, NSString*>*)machines {
#ifdef VW_WITH_NEXUS
    try {
        const Account account;
        NSMutableDictionary* names = [NSMutableDictionary dictionary];
        for (const auto& device : account.machines()) {
            names[vw::client::app_text(device.node_id)] = vw::client::app_text(device.device_name);
        }
        return names;
    } catch (const std::exception&) {
        return nil;
    }
#else
    return nil;
#endif
}

+ (NSInteger)portForNode:(NSString*)node {
#ifdef VW_WITH_NEXUS
    try {
        const Account account;
        for (const auto& device : account.machines()) {
            if (device.node_id == vw::client::text_from(node)) {
                const auto ip = vw::nexus::TunnelAddress::parse(device.tunnel_ip);
                if (ip) {
                    account.connection->refresh_mesh_peers();
                    return account.connection->open_egress(ip->text(), 13305);
                }
            }
        }
    } catch (const std::exception&) {
        return 0;
    }
#endif
    return 0;
}

@end
