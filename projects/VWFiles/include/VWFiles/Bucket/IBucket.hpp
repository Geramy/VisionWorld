#pragma once

#include <VWFiles/Bucket/BucketEntry.hpp>
#include <VWFiles/Bucket/BucketTrouble.hpp>
#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <optional>
#include <string>
#include <vector>

namespace vw::files {

/// CRTP base of a place for large files on other machines, such as S3. Every call waits for the
/// answer and throws BucketTrouble when there is none. Several threads may call at once.
/// Derived provides:
///   void do_put(const std::string& name, ByteView content, const FileHash& hash);
///   std::optional<ByteBuffer> do_get(const std::string& name);
///   void do_erase(const std::string& name);
///   std::vector<BucketEntry> do_list(const std::string& prefix, const std::string& after);
template <typename Derived>
class IBucket {
public:
    /// Replaces what has this name. `hash` is that of `content`.
    void put(const std::string& name, ByteView content, const FileHash& hash) {
        self().do_put(name, content, hash);
    }
    /// Empty when there is no such file.
    [[nodiscard]] std::optional<ByteBuffer> get(const std::string& name) { return self().do_get(name); }
    /// Nothing happens when there is no such file.
    void erase(const std::string& name) { self().do_erase(name); }

    /// Calls `each` with every entry whose name begins with `prefix`, in the order of the names.
    template <typename Each>
    void list(const std::string& prefix, Each&& each) {
        std::string after;
        while (true) {
            const auto page = self().do_list(prefix, after);
            for (const auto& entry : page) {
                each(entry);
            }
            // Whoever repeats names would keep this going for ever.
            if (page.empty() || page.back().name <= after) {
                return;
            }
            after = page.back().name;
        }
    }

protected:
    IBucket() = default;
    ~IBucket() = default;
    IBucket(const IBucket&) = default;
    IBucket& operator=(const IBucket&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::files
