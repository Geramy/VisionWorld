#pragma once

#include <VWBucket/Sign/BucketKeys.hpp>

#include <chrono>
#include <map>
#include <string>

namespace vw::bucket {

/// Signature version 4 of S3: shows that a request is from who has the keys, without sending
/// them, and that nobody changed it on its way.
struct RequestSignature {
    struct Request {
        std::string method;
        /// As they are sent: what is no letter, digit or one of "-._~" is escaped.
        std::string path;
        std::map<std::string, std::string> query;
        /// The names in small letters. All of them are signed.
        std::map<std::string, std::string> headers;
        /// SHA-256 of what is sent, in small letters and digits.
        std::string content_hash;
    };

    /// Fills in what the signature needs, and returns all headers to send.
    [[nodiscard]] static std::map<std::string, std::string> sign(Request request, const std::string& region,
                                                                 const BucketKeys& keys,
                                                                 std::chrono::sys_seconds now);

    [[nodiscard]] static std::string escaped(const std::string& text);
    /// name=value&name=value, escaped.
    [[nodiscard]] static std::string text_of(const std::map<std::string, std::string>& query);
};

}  // namespace vw::bucket
