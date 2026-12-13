#include <VWBucket/Sign/RequestSignature.hpp>

#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <openssl/evp.h>
#include <openssl/hmac.h>

#include <cstdio>
#include <span>
#include <stdexcept>
#include <string_view>

namespace vw::bucket {
namespace {

constexpr std::string_view kMethod = "AWS4-HMAC-SHA256";

std::string hash_of(const std::string& text) {
    return files::FileName::of(Sha256::of(std::as_bytes(std::span{text})));
}

Sha256::Digest keyed(std::string_view key, std::string_view text) {
    Sha256::Digest digest{};
    unsigned size = 0;
    if (HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
             reinterpret_cast<const unsigned char*>(text.data()), text.size(), digest.data(),
             &size) == nullptr) {
        throw std::runtime_error("cannot sign for the bucket");
    }
    return digest;
}

std::string_view text_of(const Sha256::Digest& digest) {
    return {reinterpret_cast<const char*>(digest.data()), digest.size()};
}

/// 20130524T000000Z
std::string written(std::chrono::sys_seconds time) {
    const auto day = std::chrono::floor<std::chrono::days>(time);
    const std::chrono::year_month_day date{day};
    const std::chrono::hh_mm_ss clock{time - day};
    std::array<char, 40> text{};
    std::snprintf(text.data(), text.size(), "%04d%02u%02uT%02d%02d%02dZ", static_cast<int>(date.year()),
                  static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()),
                  static_cast<int>(clock.hours().count()), static_cast<int>(clock.minutes().count()),
                  static_cast<int>(clock.seconds().count()));
    return text.data();
}

}  // namespace

std::string RequestSignature::escaped(const std::string& text) {
    constexpr std::string_view kDigits = "0123456789ABCDEF";
    constexpr std::string_view kPlain =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
    std::string out;
    for (const char letter : text) {
        if (kPlain.find(letter) != std::string_view::npos) {
            out += letter;
        } else {
            const auto byte = static_cast<unsigned char>(letter);
            out += '%';
            out += kDigits[byte >> 4U];
            out += kDigits[byte & 15U];
        }
    }
    return out;
}

std::string RequestSignature::text_of(const std::map<std::string, std::string>& query) {
    std::string text;
    for (const auto& [name, value] : query) {
        text += (text.empty() ? "" : "&") + escaped(name) + "=" + escaped(value);
    }
    return text;
}

std::map<std::string, std::string> RequestSignature::sign(Request request, const std::string& region,
                                                          const BucketKeys& keys,
                                                          std::chrono::sys_seconds now) {
    const auto time = written(now);
    const auto day = time.substr(0, 8);
    request.headers["x-amz-content-sha256"] = request.content_hash;
    request.headers["x-amz-date"] = time;

    std::string headers;
    std::string names;
    for (const auto& [name, value] : request.headers) {
        headers += name + ":" + value + "\n";
        names += (names.empty() ? "" : ";") + name;
    }
    const auto all = request.method + "\n" + request.path + "\n" + text_of(request.query) + "\n" + headers +
                     "\n" + names + "\n" + request.content_hash;
    const auto scope = day + "/" + region + "/s3/aws4_request";
    const auto to_sign = std::string{kMethod} + "\n" + time + "\n" + scope + "\n" + hash_of(all);

    auto key = keyed("AWS4" + keys.secret, day);
    for (const auto& part : {region, std::string{"s3"}, std::string{"aws4_request"}}) {
        key = keyed(bucket::text_of(key), part);
    }
    request.headers["authorization"] = std::string{kMethod} + " Credential=" + keys.id + "/" + scope +
                                       ",SignedHeaders=" + names + ",Signature=" +
                                       files::FileName::of(keyed(bucket::text_of(key), to_sign));
    return std::move(request.headers);
}

}  // namespace vw::bucket
