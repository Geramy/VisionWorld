#include <VWShared/Core/Sha256.hpp>

#include <gtest/gtest.h>

#include <cstdio>
#include <string>

namespace vw {
namespace {

std::string hex_of(const std::string& text) {
    std::string hex;
    for (const auto byte : Sha256::of(std::as_bytes(std::span{text}))) {
        char two[3];
        static_cast<void>(std::snprintf(two, sizeof(two), "%02x", byte));
        hex += two;
    }
    return hex;
}

// The examples that NIST gives for FIPS 180-4.
TEST(Sha256Test, KnowsTheExamples) {
    EXPECT_EQ(hex_of(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(hex_of("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(hex_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    EXPECT_EQ(hex_of(std::string(1'000'000, 'a')),
              "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

}  // namespace
}  // namespace vw
