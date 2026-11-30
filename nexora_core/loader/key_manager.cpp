#include "key_manager.h"

#include <openssl/crypto.h>

#include <cctype>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>

namespace Nexora::Loader {
namespace {

constexpr std::size_t MaxKeyFileLineLength = 4096;

int HexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void Trim(std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() &&
           std::isspace(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }

    std::size_t end = value.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }

    if (begin != 0 || end != value.size()) {
        value = value.substr(begin, end - begin);
    }
}

bool IsHexGenerationName(
    const std::string& name,
    const std::string& prefix
) {
    if (name.size() != prefix.size() + 2 ||
        name.compare(0, prefix.size(), prefix) != 0) {
        return false;
    }

    return HexValue(name[prefix.size()]) >= 0 &&
           HexValue(name[prefix.size() + 1]) >= 0;
}

bool IsCategoryKeyName(const std::string& name) {
    return IsHexGenerationName(name, "key_area_key_application_") ||
           IsHexGenerationName(name, "key_area_key_ocean_") ||
           IsHexGenerationName(name, "key_area_key_system_") ||
           IsHexGenerationName(name, "titlekek_");
}

bool IsKnown128Key(const std::string& name) {
    if (IsHexGenerationName(name, "master_key_") ||
        IsCategoryKeyName(name)) {
        return true;
    }

    return
        name == "aes_kek_generation_source" ||
        name == "aes_key_generation_source" ||
        name == "nca_key_area_key_application_source" ||
        name == "nca_key_area_key_ocean_source" ||
        name == "nca_key_area_key_system_source" ||
        name == "key_area_key_application_source" ||
        name == "key_area_key_ocean_source" ||
        name == "key_area_key_system_source" ||
        name == "titlekek_source";
}

template <std::size_t N>
bool DecodeHex(
    const std::string& value,
    std::array<std::uint8_t, N>& output
) {
    if (value.size() != N * 2) {
        return false;
    }

    std::array<std::uint8_t, N> decoded{};

    for (std::size_t i = 0; i < N; ++i) {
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

void CleanString(std::string& value) {
    if (!value.empty()) {
        OPENSSL_cleanse(value.data(), value.size());
    }
    value.clear();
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

    bool found_any = false;
    bool found_header = false;
    std::string line;

    while (std::getline(file, line)) {
        if (line.size() > MaxKeyFileLineLength) {
            CleanString(line);
            Clear();
            return false;
        }

        // Ignorar comentarios completos y comentarios al final.
        const std::size_t comment = line.find_first_of("#;");
        if (comment != std::string::npos) {
            line.erase(comment);
        }

        const std::size_t separator = line.find('=');

        if (separator == std::string::npos) {
            CleanString(line);
            continue;
        }

        std::string name = line.substr(0, separator);
        std::string value = line.substr(separator + 1);

        Trim(name);
        Trim(value);

        CleanString(line);

        if (name == "header_key") {
            if (found_header) {
                CleanString(value);
                Clear();
                return false;
            }

            NcaHeaderKey candidate{};

            const bool valid = DecodeHex(value, candidate);
            CleanString(value);

            if (!valid) {
                OPENSSL_cleanse(candidate.data(), candidate.size());
                Clear();
                return false;
            }

            header_key_ = candidate;
            OPENSSL_cleanse(candidate.data(), candidate.size());

            has_header_key_ = true;
            found_header = true;
            found_any = true;
            continue;
        }

        if (!IsKnown128Key(name)) {
            CleanString(value);
            continue;
        }

        if (keys_.find(name) != keys_.end()) {
            CleanString(value);
            Clear();
            return false;
        }

        NcaAes128Key candidate{};

        const bool valid = DecodeHex(value, candidate);
        CleanString(value);

        if (!valid) {
            OPENSSL_cleanse(candidate.data(), candidate.size());
            Clear();
            return false;
        }

        const auto inserted = keys_.emplace(name, candidate);
        OPENSSL_cleanse(candidate.data(), candidate.size());

        if (!inserted.second) {
            Clear();
            return false;
        }

        found_any = true;
    }

    CleanString(line);

    if (file.bad() || !found_any) {
        Clear();
        return false;
    }

    loaded_ = true;
    return true;
}

bool KeyManager::IsLoaded() const {
    return loaded_;
}

bool KeyManager::HasHeaderKey() const {
    return loaded_ && has_header_key_;
}

const NcaHeaderKey* KeyManager::GetHeaderKey() const {
    return HasHeaderKey() ? &header_key_ : nullptr;
}

bool KeyManager::HasKey(const std::string& name) const {
    return loaded_ && keys_.find(name) != keys_.end();
}

const NcaAes128Key* KeyManager::GetKey(
    const std::string& name
) const {
    if (!loaded_) {
        return nullptr;
    }

    const auto it = keys_.find(name);

    return it == keys_.end() ? nullptr : &it->second;
}

const NcaAes128Key* KeyManager::GetMasterKey(
    std::uint8_t generation
) const {
    char name[14]{};

    std::snprintf(
        name,
        sizeof(name),
        "master_key_%02x",
        static_cast<unsigned int>(generation)
    );

    return GetKey(name);
}

std::size_t KeyManager::KeyCount() const {
    return loaded_ ? keys_.size() : 0;
}

void KeyManager::Clear() {
    OPENSSL_cleanse(header_key_.data(), header_key_.size());

    for (auto& entry : keys_) {
        OPENSSL_cleanse(
            entry.second.data(),
            entry.second.size()
        );
    }

    keys_.clear();

    has_header_key_ = false;
    loaded_ = false;
}

} // namespace Nexora::Loader
