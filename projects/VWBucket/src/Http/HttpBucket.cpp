#include <VWBucket/Http/HttpBucket.hpp>

#include <VWBucket/Http/ListReader.hpp>
#include <VWBucket/Sign/RequestSignature.hpp>

#include <httplib.h>

#include <chrono>
#include <span>

namespace vw::bucket {
namespace {

constexpr std::chrono::seconds kConnectTime{2};
/// Without a single byte.
constexpr std::chrono::seconds kSilence{5};
constexpr std::size_t kLargestAnswer = std::size_t{256} << 20U;

}  // namespace

HttpBucket::HttpBucket(BucketSettings settings) : settings_(std::move(settings)) {
    while (settings_.address.ends_with('/')) {
        settings_.address.pop_back();
    }
    host_ = settings_.address.substr(settings_.address.find("//") + 2);
}

HttpBucket::~HttpBucket() = default;

std::unique_ptr<httplib::Client> HttpBucket::connection() {
    {
        const std::scoped_lock lock{mutex_};
        if (!idle_.empty()) {
            auto connection = std::move(idle_.back());
            idle_.pop_back();
            return connection;
        }
    }
    auto connection = std::make_unique<httplib::Client>(settings_.address);
    connection->set_connection_timeout(kConnectTime);
    connection->set_read_timeout(kSilence);
    connection->set_write_timeout(kSilence);
    connection->set_keep_alive(true);
    connection->set_follow_location(false);
    connection->set_path_encode(false);
    connection->set_payload_max_length(kLargestAnswer);
    return connection;
}

void HttpBucket::give_back(std::unique_ptr<httplib::Client> connection) {
    const std::scoped_lock lock{mutex_};
    idle_.push_back(std::move(connection));
}

httplib::Response HttpBucket::ask(const std::string& method, const std::string& name, const Query& query,
                                  ByteView content, const std::string& content_hash, bool may_be_missing) {
    RequestSignature::Request to_sign{.method = method,
                                      .path = "/" + settings_.bucket + (name.empty() ? "" : "/" + name),
                                      .query = query,
                                      .headers = {{"host", host_}},
                                      .content_hash = content_hash};
    httplib::Request request;
    request.method = method;
    request.path = to_sign.path + (query.empty() ? "" : "?" + RequestSignature::text_of(query));
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    for (const auto& [header, value] :
         RequestSignature::sign(std::move(to_sign), settings_.region, settings_.keys, now)) {
        request.set_header(header, value);
    }
    request.body.assign(reinterpret_cast<const char*>(content.data()), content.size());

    auto connection = this->connection();
    auto answer = connection->send(request);
    if (!answer) {
        throw files::BucketTrouble("it does not answer (" + httplib::to_string(answer.error()) + ")");
    }
    give_back(std::move(connection));
    const bool is_missing = answer->status == httplib::StatusCode::NotFound_404 && may_be_missing;
    if (answer->status / 100 != 2 && !is_missing) {
        throw files::BucketTrouble("it refuses with " + std::to_string(answer->status));
    }
    return *std::move(answer);
}

void HttpBucket::do_put(const std::string& name, ByteView content, const files::FileHash& hash) {
    static_cast<void>(ask("PUT", name, {}, content, files::FileName::of(hash), false));
}

std::optional<ByteBuffer> HttpBucket::do_get(const std::string& name) {
    const auto answer = ask("GET", name, {}, {}, files::FileName::of(Sha256::of({})), true);
    if (answer.status == httplib::StatusCode::NotFound_404) {
        return std::nullopt;
    }
    const auto bytes = std::as_bytes(std::span{answer.body});
    return ByteBuffer{bytes.begin(), bytes.end()};
}

void HttpBucket::do_erase(const std::string& name) {
    static_cast<void>(ask("DELETE", name, {}, {}, files::FileName::of(Sha256::of({})), true));
}

std::vector<files::BucketEntry> HttpBucket::do_list(const std::string& prefix, const std::string& after) {
    Query query{{"list-type", "2"}, {"prefix", prefix}};
    if (!after.empty()) {
        query["start-after"] = after;
    }
    return ListReader::read(ask("GET", "", query, {}, files::FileName::of(Sha256::of({})), false).body);
}

}  // namespace vw::bucket
