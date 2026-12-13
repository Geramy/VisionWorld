#include <VWBucket/Http/HttpBucket.hpp>
#include <VWFiles/Bucket/BucketNames.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <exception>
#include <string_view>
#include <vector>

/// vw_bucket look | measure   Uses the bucket that VW_BUCKET_FILE names. `measure` writes a few
/// files below trial/, reads them and takes them away again.
namespace {

using vw::bucket::HttpBucket;
using Clock = std::chrono::steady_clock;

void look(HttpBucket& bucket) {
    for (const auto prefix : {vw::files::BucketNames::kFiles, vw::files::BucketNames::kMarks}) {
        std::uint64_t files = 0;
        std::uint64_t bytes = 0;
        bucket.list(std::string{prefix}, [&](const auto& entry) {
            ++files;
            bytes += entry.size;
        });
        std::printf("%s %llu files, %llu bytes\n", std::string{prefix}.c_str(),
                    static_cast<unsigned long long>(files), static_cast<unsigned long long>(bytes));
    }
}

/// The middle one and the longest of several tries, in milliseconds.
template <typename Try>
void time(const char* what, std::size_t bytes, Try&& one_try) {
    std::vector<double> times;
    for (int i = 0; i < 10; ++i) {
        const auto before = Clock::now();
        one_try();
        times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - before).count());
    }
    std::ranges::sort(times);
    const auto middle = times[times.size() / 2];
    std::printf("%-6s %9zu bytes: %8.2f ms, longest %8.2f ms, %7.1f MB/s\n", what, bytes, middle,
                times.back(), static_cast<double>(bytes) / middle / 1'000.0);
}

void measure(HttpBucket& bucket) {
    const std::string name = "trial/file";
    for (const std::size_t size : {std::size_t{1} << 10U, std::size_t{1} << 20U, std::size_t{12} << 20U}) {
        vw::ByteBuffer content(size);
        std::ranges::generate(content, [i = 0U]() mutable { return std::byte(i++ * 2'654'435'761U >> 24U); });
        const auto hash = vw::Sha256::of(content);
        time("write", size, [&] { bucket.put(name, content, hash); });
        bool is_same = true;
        time("read", size, [&] { is_same = bucket.get(name) == content && is_same; });
        if (!is_same) {
            throw vw::files::BucketTrouble("it gives back something else");
        }
    }
    time("ask", 0, [&] { static_cast<void>(bucket.get("trial/nothing")); });
    bucket.erase(name);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view wish = argc == 2 ? argv[1] : "";
    try {
        const auto settings = vw::bucket::BucketSettings::from_environment();
        if (settings && (wish == "look" || wish == "measure")) {
            HttpBucket bucket{*settings};
            wish == "look" ? look(bucket) : measure(bucket);
            return 0;
        }
        std::fputs("Usage: VW_BUCKET_FILE=... vw_bucket look|measure\n", stderr);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "The bucket: %s\n", error.what());
    }
    return 2;
}
