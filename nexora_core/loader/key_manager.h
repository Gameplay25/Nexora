#pragma once

#include "nca_header_crypto.h"

#include <string>

namespace Nexora::Loader {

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

    const NcaHeaderKey* GetHeaderKey() const;

    void Clear();

private:
    NcaHeaderKey header_key_{};
    bool loaded_ = false;
};

}
