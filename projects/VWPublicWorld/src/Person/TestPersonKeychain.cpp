#include <VWPublicWorld/Person/TestPersonKeychain.hpp>

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace vw::publicworld {
namespace {

struct Release {
    void operator()(CFTypeRef object) const { CFRelease(object); }
};
template <typename Ref>
using Held = std::unique_ptr<std::remove_pointer_t<Ref>, Release>;

Held<CFMutableDictionaryRef> new_query() {
    Held<CFMutableDictionaryRef> query{CFDictionaryCreateMutable(
        nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks)};
    CFDictionarySetValue(query.get(), kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(query.get(), kSecAttrService, CFSTR("vision-world.public-test-person"));
    CFDictionarySetValue(query.get(), kSecUseDataProtectionKeychain, kCFBooleanTrue);
    return query;
}

void require(OSStatus status) {
    if (status != errSecSuccess) {
        throw std::runtime_error("the Keychain does not give the person of the test world: " +
                                 std::to_string(status));
    }
}

std::optional<TestPerson> load() {
    const auto query = new_query();
    CFDictionarySetValue(query.get(), kSecReturnData, kCFBooleanTrue);
    CFTypeRef result = nullptr;
    const auto status = SecItemCopyMatching(query.get(), &result);
    if (status == errSecItemNotFound) {
        return std::nullopt;
    }
    require(status);
    const Held<CFDataRef> data{static_cast<CFDataRef>(result)};
    TestPerson::Secret secret{};
    if (CFDataGetLength(data.get()) != static_cast<CFIndex>(secret.size())) {
        throw std::runtime_error("what the Keychain has is no person of the test world");
    }
    std::copy_n(CFDataGetBytePtr(data.get()), secret.size(), secret.begin());
    return TestPerson{secret};
}

}  // namespace

TestPerson TestPersonKeychain::load_or_create() {
    if (const auto known = load()) {
        return *known;
    }
    const auto person = TestPerson::random();
    const auto item = new_query();
    const Held<CFDataRef> value{CFDataCreate(nullptr, person.secret().data(),
                                             static_cast<CFIndex>(person.secret().size()))};
    CFDictionarySetValue(item.get(), kSecValueData, value.get());
    CFDictionarySetValue(item.get(), kSecAttrLabel, CFSTR("Nexus Vision World, test world"));
    CFDictionarySetValue(item.get(), kSecAttrAccessible,
                         kSecAttrAccessibleAfterFirstUnlockThisDeviceOnly);
    require(SecItemAdd(item.get(), nullptr));
    return person;
}

void TestPersonKeychain::forget() {
    if (const auto status = SecItemDelete(new_query().get()); status != errSecItemNotFound) {
        require(status);
    }
}

}  // namespace vw::publicworld
