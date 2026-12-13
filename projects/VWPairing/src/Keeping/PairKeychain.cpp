#include <VWPairing/Keeping/PairKeychain.hpp>

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <memory>
#include <string>
#include <type_traits>

namespace vw::pairing {
namespace {

struct Release {
    void operator()(CFTypeRef object) const { CFRelease(object); }
};
template <typename Ref>
using Held = std::unique_ptr<std::remove_pointer_t<Ref>, Release>;

Held<CFDataRef> data_of(View bytes) {
    return Held<CFDataRef>{CFDataCreate(nullptr, bytes.data(), static_cast<CFIndex>(bytes.size()))};
}

View bytes_of(CFDataRef data) {
    return data == nullptr ? View{} : View{CFDataGetBytePtr(data), static_cast<std::size_t>(CFDataGetLength(data))};
}

Held<CFMutableDictionaryRef> query_for_all() {
    Held<CFMutableDictionaryRef> query{CFDictionaryCreateMutable(
        nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks)};
    CFDictionarySetValue(query.get(), kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(query.get(), kSecAttrService, CFSTR("vision-world.pair"));
    CFDictionarySetValue(query.get(), kSecAttrSynchronizable, kCFBooleanFalse);
    CFDictionarySetValue(query.get(), kSecUseDataProtectionKeychain, kCFBooleanTrue);
    return query;
}

Held<CFMutableDictionaryRef> query_for(const Bytes32& name) {
    auto query = query_for_all();
    CFDictionarySetValue(query.get(), kSecAttrGeneric, data_of(name).get());
    // Only this counts when the system tells two items apart.
    constexpr char kDigits[] = "0123456789abcdef";
    std::string text;
    for (const auto byte : name) {
        text += {kDigits[byte >> 4], kDigits[byte & 15]};
    }
    const Held<CFStringRef> account{CFStringCreateWithCString(nullptr, text.c_str(), kCFStringEncodingASCII)};
    CFDictionarySetValue(query.get(), kSecAttrAccount, account.get());
    return query;
}

}  // namespace

std::vector<Pair> PairKeychain::do_all() {
    const auto query = query_for_all();
    CFDictionarySetValue(query.get(), kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(query.get(), kSecReturnAttributes, kCFBooleanTrue);
    CFDictionarySetValue(query.get(), kSecMatchLimit, kSecMatchLimitAll);
    CFTypeRef result = nullptr;
    if (SecItemCopyMatching(query.get(), &result) != errSecSuccess) {
        return {};
    }
    const Held<CFArrayRef> items{static_cast<CFArrayRef>(result)};
    std::vector<Pair> pairs;
    for (CFIndex i = 0; i < CFArrayGetCount(items.get()); ++i) {
        const auto item = static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(items.get(), i));
        const auto name = bytes_of(static_cast<CFDataRef>(CFDictionaryGetValue(item, kSecAttrGeneric)));
        const auto value = bytes_of(static_cast<CFDataRef>(CFDictionaryGetValue(item, kSecValueData)));
        if (name.size() != Bytes32{}.size()) {
            continue;
        }
        if (const auto pair = Pair::from_bytes(bytes_at(name, 0), value)) {
            pairs.push_back(*pair);
        }
    }
    return pairs;
}

bool PairKeychain::do_keep(const Pair& pair) {
    const auto item = query_for(pair.keys.name);
    CFDictionarySetValue(item.get(), kSecValueData, data_of(pair.to_bytes()).get());
    CFDictionarySetValue(item.get(), kSecAttrLabel, CFSTR("Nexus Vision World pair"));
    CFDictionarySetValue(item.get(), kSecAttrAccessible, kSecAttrAccessibleWhenUnlockedThisDeviceOnly);
    return SecItemAdd(item.get(), nullptr) == errSecSuccess;
}

void PairKeychain::do_remove(const Bytes32& name) {
    SecItemDelete(query_for(name).get());
}

void PairKeychain::remove_all() {
    SecItemDelete(query_for_all().get());
}

}  // namespace vw::pairing
