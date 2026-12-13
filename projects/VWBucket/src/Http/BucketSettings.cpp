#include <VWBucket/Http/BucketSettings.hpp>

#include <cstdlib>
#include <fstream>
#include <map>
#include <stdexcept>

namespace vw::bucket {

std::optional<BucketSettings> BucketSettings::from_environment() {
    const auto* file = std::getenv("VW_BUCKET_FILE");
    return file != nullptr && *file != '\0' ? std::optional{from_file(file)} : std::nullopt;
}

BucketSettings BucketSettings::from_file(const std::filesystem::path& file) {
    namespace fs = std::filesystem;
    std::error_code error;
    const auto rights = fs::status(file, error).permissions();
    if (error || !fs::is_regular_file(file, error)) {
        throw std::runtime_error("There is no file " + file.string());
    }
    if ((rights & (fs::perms::group_all | fs::perms::others_all)) != fs::perms::none) {
        throw std::runtime_error("Others can read " + file.string() + ". Run: chmod 600 " + file.string());
    }
    BucketSettings settings;
    const std::map<std::string, std::string*> all{{"address", &settings.address},
                                                  {"region", &settings.region},
                                                  {"bucket", &settings.bucket},
                                                  {"key", &settings.keys.id},
                                                  {"secret", &settings.keys.secret}};
    std::ifstream input{file};
    for (std::string line; std::getline(input, line);) {
        const auto found = all.find(line.substr(0, line.find('=')));
        if (found != all.end() && line.size() > found->first.size()) {
            *found->second = line.substr(found->first.size() + 1);
        }
    }
    for (const auto& [name, value] : all) {
        if (value->empty()) {
            throw std::runtime_error("There is no line " + name + "= in " + file.string());
        }
    }
    if (!settings.address.starts_with("http://") && !settings.address.starts_with("https://")) {
        throw std::runtime_error("The address in " + file.string() + " begins with http:// or https://");
    }
    return settings;
}

}  // namespace vw::bucket
