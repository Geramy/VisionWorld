#include <VWServer/Chat/Sealer.hpp>

#include <span>
#include <string_view>
#include <utility>
#include <variant>

namespace vw::server {
namespace {

void append(ByteBuffer& out, std::uint64_t number) {
    const auto bytes = std::as_bytes(std::span{&number, 1});
    out.insert(out.end(), bytes.begin(), bytes.end());
}
/// With its length, so that nothing can move from one text to the next.
void append(ByteBuffer& out, std::string_view text) {
    append(out, std::uint64_t{text.size()});
    const auto bytes = std::as_bytes(std::span{text});
    out.insert(out.end(), bytes.begin(), bytes.end());
}

struct Number {
    std::uint64_t operator()(const chat::Nearby&) const { return 0; }
    std::uint64_t operator()(auto id) const { return static_cast<std::uint64_t>(id); }
};

ByteBuffer bytes_of(const chat::Message& message, PersonId reader) {
    ByteBuffer bytes;
    bytes.reserve(8 * sizeof(std::uint64_t) + message.name.size() + message.text.size());
    append(bytes, static_cast<std::uint64_t>(reader));
    append(bytes, static_cast<std::uint64_t>(message.id));
    append(bytes, std::uint64_t{message.audience.index()});
    append(bytes, std::visit(Number{}, message.audience));
    append(bytes, static_cast<std::uint64_t>(message.from));
    append(bytes, static_cast<std::uint64_t>(message.sent_at_ms));
    append(bytes, message.name);
    append(bytes, message.text);
    return bytes;
}

}  // namespace

void Sealer::seal(chat::Message& message, PersonId reader, TimePoint now) {
    renew(now);
    message.seal = KeyedHash::of(bytes_of(message, reader), key_);
}

bool Sealer::is_genuine(const chat::Message& message, PersonId reader, TimePoint now) {
    renew(now);
    const auto bytes = bytes_of(message, reader);
    return message.seal == KeyedHash::of(bytes, key_) ||
           message.seal == KeyedHash::of(bytes, key_before_);
}

void Sealer::renew(TimePoint now) {
    if (!made_at_) {
        made_at_ = now;
    }
    const auto age = now - *made_at_;
    if (age >= kKeyLife) {
        key_before_ = age >= 2 * kKeyLife ? KeyedHash::Key::random() : key_;
        key_ = KeyedHash::Key::random();
        made_at_ = now;
    }
}

}  // namespace vw::server
