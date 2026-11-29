#include "key_manager.h"

#include <openssl/crypto.h>

#include <cctype>
#include <fstream>
#include <string>

namespace Nexora::Loader {
namespace {

int HexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool DecodeHeaderKey(
    const std::string& value,
    NcaHeaderKey& output
) {
    if (value.size() != NcaHeaderKeySize * 2) {
        return false;
    }

    NcaHeaderKey decoded{};

    for (std::size_t i = 0; i < decoded.size(); ++i) {
        const int high = HexValue(value[i * 2]);
        const int low = HexValue(value[i * 2 + 1]);

        if (high < 0 || low < 0) {
            OPENSSL_cleanse(decoded.data(), decoded.size());
            return false;
        }

        decoded[i] = static_cast<std::uint8_t>(
            (high << 4) | low
        );
    }

    output = decoded;
    OPENSSL_cleanse(decoded.data(), decoded.size());
    return true;
}

} // namespace

KeyManager::~KeyManager() {
    Clear();
}

bool KeyManager::Load(const std::string& path) {
    Clear();

    std::ifstream file(path);

    if (!file.is_open()) {
        return false;
    }

    std::string line;

    while (std::getline(file, line)) {
        const std::size_t separator = line.find('=');

        if (separator == std::string::npos) {
            continue;
        }

        std::string name = line.substr(0, separator);

        while (!name.empty() &&
               std::isspace(static_cast<unsigned char>(name.back()))) {
            name.pop_back();
        }

        std::size_t start = 0;

        while (start < name.size() &&
               std::isspace(static_cast<unsigned char>(name[start]))) {
            ++start;
        }

        name.erase(0, start);

        if (name != "header_key") {
            continue;
        }

        std::string value = line.substr(separator + 1);

        while (!value.empty() &&
               std::isspace(static_cast<unsigned char>(value.back()))) {
            value.pop_back();
        }

        std::size_t value_start = 0;

        while (value_start < value.size() &&
               std::isspace(static_cast<unsigned char>(value[value_start]))) {
            ++value_start;
        }

        value.erase(0, value_start);

        NcaHeaderKey candidate{};

        const bool valid = DecodeHeaderKey(value, candidate);

        OPENSSL_cleanse(value.data(), value.size());
        OPENSSL_cleanse(line.data(), line.size());

        if (!valid) {
            OPENSSL_cleanse(candidate.data(), candidate.size());
            return false;
        }

        header_key_ = candidate;
        loaded_ = true;

        OPENSSL_cleanse(candidate.data(), candidate.size());
        return true;
    }

    OPENSSL_cleanse(line.data(), line.size());
    return false;
}

bool KeyManager::IsLoaded() const {
    return loaded_;
}

const NcaHeaderKey* KeyManager::GetHeaderKey() const {
    return loaded_ ? &header_key_ : nullptr;
}

void KeyManager::Clear() {
    OPENSSL_cleanse(header_key_.data(), header_key_.size());
    loaded_ = false;
}

} // namespace Nexora::Loader
