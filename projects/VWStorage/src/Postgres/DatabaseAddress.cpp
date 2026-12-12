#include <VWStorage/Postgres/DatabaseAddress.hpp>

#include <libpq-fe.h>
#include <sys/stat.h>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace vw::storage {

std::optional<DatabaseAddress> DatabaseAddress::from_environment() {
    if (const auto* file = std::getenv("VW_DATABASE_FILE"); file != nullptr && *file != '\0') {
        return from_file(file);
    }
    if (const auto* text = std::getenv("VW_DATABASE"); text != nullptr && *text != '\0') {
        return DatabaseAddress{text};
    }
    return std::nullopt;
}

DatabaseAddress DatabaseAddress::from_file(const std::filesystem::path& file) {
    struct stat status {};
    if (::stat(file.c_str(), &status) != 0 || !S_ISREG(status.st_mode)) {
        throw std::runtime_error("There is no file " + file.string());
    }
    if ((status.st_mode & (S_IRWXG | S_IRWXO)) != 0) {
        throw std::runtime_error("Others can read " + file.string() + ". Run: chmod 600 " +
                                 file.string());
    }
    std::ifstream input{file, std::ios::binary};
    std::string text{std::istreambuf_iterator<char>{input}, {}};
    if (!input) {
        throw std::runtime_error("Cannot read " + file.string());
    }
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) {
        text.pop_back();
    }
    return DatabaseAddress{std::move(text)};
}

DatabaseAddress::DatabaseAddress(std::string text) : text_(std::move(text)) {
    char* message = nullptr;
    auto* options = PQconninfoParse(text_.c_str(), &message);
    // The message quotes the text, and with it perhaps the password.
    PQfreemem(message);
    if (options == nullptr || text_.empty()) {
        PQconninfoFree(options);
        throw std::runtime_error("The address of the database cannot be read. It looks like "
                                 "host=/run/postgresql dbname=vision_world");
    }
    PQconninfoFree(options);
}

}  // namespace vw::storage
