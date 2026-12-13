#pragma once

#include <VWBucket/Http/BucketSettings.hpp>
#include <VWFiles/Bucket/IBucket.hpp>

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace httplib {
class Client;
struct Request;
struct Response;
}  // namespace httplib

namespace vw::bucket {

/// A bucket that speaks S3 over HTTP. The certificate of an https address is always checked.
class HttpBucket : public files::IBucket<HttpBucket> {
public:
    explicit HttpBucket(BucketSettings settings);
    ~HttpBucket();
    HttpBucket(const HttpBucket&) = delete;
    HttpBucket& operator=(const HttpBucket&) = delete;

private:
    friend class files::IBucket<HttpBucket>;
    using Query = std::map<std::string, std::string>;

    void do_put(const std::string& name, ByteView content, const files::FileHash& hash);
    [[nodiscard]] std::optional<ByteBuffer> do_get(const std::string& name);
    void do_erase(const std::string& name);
    [[nodiscard]] std::vector<files::BucketEntry> do_list(const std::string& prefix,
                                                          const std::string& after);

    /// Throws files::BucketTrouble when there is no good answer. `may_be_missing` also allows
    /// that nothing has this name.
    [[nodiscard]] httplib::Response ask(const std::string& method, const std::string& name,
                                        const Query& query, ByteView content,
                                        const std::string& content_hash, bool may_be_missing);
    [[nodiscard]] std::unique_ptr<httplib::Client> connection();
    void give_back(std::unique_ptr<httplib::Client> connection);

    BucketSettings settings_;
    /// The name and port of the machine, as the signature needs it.
    std::string host_;
    std::mutex mutex_;
    /// Connections that nobody uses at the moment.
    std::vector<std::unique_ptr<httplib::Client>> idle_;
};

}  // namespace vw::bucket
