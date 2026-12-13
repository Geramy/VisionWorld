#include <VWNexusNet/Identity/SharedKeychain.hpp>

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <memory>
#include <stdexcept>
#include <type_traits>

namespace vw::nexus {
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
    CFDictionarySetValue(query.get(), kSecAttrService, CFSTR("vision-world.person"));
    CFDictionarySetValue(query.get(), kSecAttrSynchronizable, kCFBooleanTrue);
    CFDictionarySetValue(query.get(), kSecUseDataProtectionKeychain, kCFBooleanTrue);
    return query;
}

[[noreturn]] void refuse(OSStatus status) {
    throw std::runtime_error("the Keychain does not give the key of this person: " +
                             std::to_string(status));
}

std::string text_of(CFStringRef string) {
    std::string text(64, '\0');
    if (string == nullptr || !CFStringGetCString(string, text.data(),
                                                 static_cast<CFIndex>(text.size()),
                                                 kCFStringEncodingASCII)) {
        return {};
    }
    return text.c_str();
}

}  // namespace

std::map<std::string, std::vector<std::uint8_t>> SharedKeychain::read_all() {
    const auto query = new_query();
    CFDictionarySetValue(query.get(), kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(query.get(), kSecReturnAttributes, kCFBooleanTrue);
    CFDictionarySetValue(query.get(), kSecMatchLimit, kSecMatchLimitAll);
    CFTypeRef result = nullptr;
    const auto status = SecItemCopyMatching(query.get(), &result);
    if (status == errSecItemNotFound) {
        return {};
    }
    if (status != errSecSuccess) {
        refuse(status);
    }
    const Held<CFArrayRef> items{static_cast<CFArrayRef>(result)};
    std::map<std::string, std::vector<std::uint8_t>> all;
    for (CFIndex index = 0; index < CFArrayGetCount(items.get()); ++index) {
        const auto item = static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(items.get(), index));
        const auto data = static_cast<CFDataRef>(CFDictionaryGetValue(item, kSecValueData));
        const auto name = static_cast<CFStringRef>(CFDictionaryGetValue(item, kSecAttrAccount));
        if (data != nullptr) {
            const auto* bytes = CFDataGetBytePtr(data);
            const auto* end = bytes + CFDataGetLength(data);
            all.emplace(text_of(name), std::vector<std::uint8_t>(bytes, end));
        }
    }
    return all;
}

void SharedKeychain::add(const std::string& name, std::span<const std::uint8_t> bytes) {
    const auto item = new_query();
    const Held<CFStringRef> account{
        CFStringCreateWithCString(nullptr, name.c_str(), kCFStringEncodingASCII)};
    const Held<CFDataRef> value{
        CFDataCreate(nullptr, bytes.data(), static_cast<CFIndex>(bytes.size()))};
    CFDictionarySetValue(item.get(), kSecAttrAccount, account.get());
    CFDictionarySetValue(item.get(), kSecValueData, value.get());
    CFDictionarySetValue(item.get(), kSecAttrLabel, CFSTR("Nexus Vision World"));
    // An item that only opens on this headset would not be carried to another.
    CFDictionarySetValue(item.get(), kSecAttrAccessible, kSecAttrAccessibleAfterFirstUnlock);
    if (const auto status = SecItemAdd(item.get(), nullptr); status != errSecSuccess) {
        refuse(status);
    }
}

void SharedKeychain::remove_all() {
    const auto status = SecItemDelete(new_query().get());
    if (status != errSecSuccess && status != errSecItemNotFound) {
        refuse(status);
    }
}

}  // namespace vw::nexus
