#include <VWClient/App/TestServer.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/TestServerField.h>
#include <VWClientCore/Names/DisplayName.hpp>
#include <VWClientCore/Net/ServerAddress.hpp>

// A build without the field has none of this, so that one can look into the app for it.
#if defined(VW_DEVELOPMENT) && !defined(VW_WITH_NEXUS)

static NSString* const kAddress = @"TestServer";
static NSString* const kPerson = @"TestServerPerson";

static std::string saved(NSString* key) {
    return vw::client::text_from([NSUserDefaults.standardUserDefaults stringForKey:key]);
}

namespace vw::client {

std::string TestServer::address() {
    const auto typed = saved(kAddress);
    return ServerAddress::parse_private(typed) ? typed : std::string{};
}

std::string TestServer::person() {
    return saved(kPerson);
}

}  // namespace vw::client

@implementation VWTestServerField

+ (BOOL)isOffered {
    return YES;
}

+ (void)settlePerson {
    const auto name = vw::client::DisplayName::from(saved(@"DisplayName"));
    // Everybody without a name is called kNobody, so that one is no person.
    if (self.address != nil && self.person == nil && name != vw::client::DisplayName::kNobody) {
        [NSUserDefaults.standardUserDefaults setObject:vw::client::app_text(name) forKey:kPerson];
    }
}

+ (void)forgetPerson {
    [NSUserDefaults.standardUserDefaults removeObjectForKey:kPerson];
}

#else

namespace vw::client {

std::string TestServer::address() {
    return {};
}

std::string TestServer::person() {
    return {};
}

}  // namespace vw::client

@implementation VWTestServerField

+ (BOOL)isOffered {
    return NO;
}

+ (void)settlePerson {
}

+ (void)forgetPerson {
}

#endif

+ (nullable NSString*)address {
    const auto address = vw::client::TestServer::address();
    return address.empty() ? nil : vw::client::app_text(address);
}

+ (nullable NSString*)person {
    const auto person = vw::client::TestServer::person();
    return person.empty() ? nil : vw::client::app_text(person);
}

+ (BOOL)takes:(NSString*)typed {
    return vw::client::ServerAddress::parse_private(vw::client::text_from(typed)).has_value();
}

@end
