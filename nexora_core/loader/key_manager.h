#pragma once

#include "nca_header_crypto.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t NcaAes128KeySize = 16;

using NcaAes128Key = std::array<std::uint8_t, NcaAes128KeySize>;

class KeyManager {
public:
    KeyManager() = default;
    ~KeyManager();

    KeyManager(const KeyManager&) = delete;
    KeyManager& operator=(const KeyManager&) = delete;

    KeyManager(KeyManager&&) = delete;
    KeyManager& operator=(KeyManager&&) = delete;

    bool Load(const std::string& path);

    bool IsLoaded() const;
    bool HasHeaderKey() const;

    const NcaHeaderKey* GetHeaderKey() const;

    bool HasKey(const std::string& name) const;
    const NcaAes128Key* GetKey(const std::string& name) const;
    const NcaAes128Key* GetMasterKey(std::uint8_t generation) const;

    std::size_t KeyCount() const;

    void Clear();

private:
    NcaHeaderKey header_key_{};
    bool has_header_key_ = false;
    bool loaded_ = false;

    std::map<std::string, NcaAes128Key> keys_;
};

}
