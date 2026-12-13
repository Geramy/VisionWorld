#include <VWBucket/Sign/RequestSignature.hpp>

#include <gtest/gtest.h>

namespace vw::bucket {
namespace {

using namespace std::chrono_literals;

/// The examples in "Signature calculations for the authorization header" of the S3 API.
class RequestSignatureTest : public testing::Test {
protected:
    static constexpr auto kNothing = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";

    [[nodiscard]] static std::string signature_of(RequestSignature::Request request) {
        request.headers["host"] = "examplebucket.s3.amazonaws.com";
        constexpr std::chrono::sys_days day{std::chrono::year{2013} / 5 / 24};
        const auto header = RequestSignature::sign(
            std::move(request), "us-east-1",
            {"AKIAIOSFODNN7EXAMPLE", "wJalrXUtnFEMI/K7MDENG/bPxRfiCYEXAMPLEKEY"}, day)["authorization"];
        return header.substr(header.rfind('=') + 1);
    }
};

TEST_F(RequestSignatureTest, SignsTheReadingOfAFile) {
    EXPECT_EQ(signature_of({.method = "GET",
                            .path = "/test.txt",
                            .query = {},
                            .headers = {{"range", "bytes=0-9"}},
                            .content_hash = kNothing}),
              "f0e8bdb87c964420e857bd35b5d6ed310bd44f0170aba48dd91039c6036bdb41");
}

TEST_F(RequestSignatureTest, SignsTheWritingOfAFile) {
    EXPECT_EQ(signature_of({.method = "PUT",
                            .path = "/" + RequestSignature::escaped("test$file.text"),
                            .query = {},
                            .headers = {{"date", "Fri, 24 May 2013 00:00:00 GMT"},
                                        {"x-amz-storage-class", "REDUCED_REDUNDANCY"}},
                            .content_hash =
                                "44ce7dd67c959e0d3524ffac1771dfbba87d2b6b4b4e99e42034a8b803f8b072"}),
              "98ad721746da40c64f1a55b78f14c238d841ea1380cd77a1b5971af0ece108bd");
}

TEST_F(RequestSignatureTest, SignsAList) {
    EXPECT_EQ(signature_of({.method = "GET",
                            .path = "/",
                            .query = {{"max-keys", "2"}, {"prefix", "J"}},
                            .headers = {},
                            .content_hash = kNothing}),
              "34b48302e7b5fa45bde8084f4b7868a86f0a534bc59db6670ed5711ef69dc6f7");
}

TEST_F(RequestSignatureTest, EscapesWhatIsNotPlain) {
    EXPECT_EQ(RequestSignature::text_of({{"prefix", "files/ä b"}, {"a", "1"}}),
              "a=1&prefix=files%2F%C3%A4%20b");
}

}  // namespace
}  // namespace vw::bucket
