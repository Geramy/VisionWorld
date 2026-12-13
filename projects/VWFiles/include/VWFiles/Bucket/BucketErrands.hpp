#pragma once

#include <VWFiles/Bucket/BucketBooks.hpp>
#include <VWFiles/Bucket/BucketNames.hpp>
#include <VWFiles/Bucket/IBucket.hpp>
#include <VWFiles/Shelf/DiskShelf.hpp>

namespace vw::files {

/// What is done with a bucket. Every call waits for it and throws BucketTrouble.
template <typename Bucket>
class BucketErrands {
public:
    BucketErrands(Bucket& bucket, DiskShelf& disk) : bucket_(bucket), disk_(disk) {}

    struct Contents {
        std::vector<BucketEntry> files;
        std::vector<BucketEntry> marks;
    };
    [[nodiscard]] Contents look() {
        Contents found;
        bucket_.list(std::string{BucketNames::kFiles}, [&](const auto& one) { found.files.push_back(one); });
        bucket_.list(std::string{BucketNames::kMarks}, [&](const auto& one) { found.marks.push_back(one); });
        return found;
    }

    /// False when there is nothing to upload any more.
    [[nodiscard]] bool run(const BucketBooks::Task& task) {
        using Step = BucketBooks::Step;
        switch (task.step) {
            case Step::Upload: {
                const auto content = disk_.read(task.hash);
                if (!content) {
                    return false;
                }
                bucket_.put(BucketNames::file(task.hash), *content, task.hash);
                break;
            }
            case Step::Erase: bucket_.erase(BucketNames::file(task.hash)); break;
            case Step::SetMark: bucket_.put(BucketNames::mark(task.hash), {}, Sha256::of({})); break;
            case Step::TakeMark: bucket_.erase(BucketNames::mark(task.hash)); break;
        }
        return true;
    }

    /// Empty when the bucket does not have it, or something else under its name.
    [[nodiscard]] std::optional<ByteBuffer> fetch(const FileHash& hash) {
        auto content = bucket_.get(BucketNames::file(hash));
        return content && Sha256::of(*content) == hash ? std::move(content) : std::nullopt;
    }

private:
    Bucket& bucket_;
    DiskShelf& disk_;
};

}  // namespace vw::files
