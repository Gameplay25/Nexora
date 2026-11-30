#include "loader/key_manager.h"
#include "loader/nca_key_area_pipeline.h"

#include <openssl/evp.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>

using namespace Nexora::Loader;

namespace {

int failures = 0;

void Check(bool condition, const char* name) {
    if (condition) {
        std::cout << "PASS: " << name << '\n';
    } else {
        std::cout << "FAIL: " << name << '\n';
        ++failures;
    }
}

std::string ToHex(const NcaAes128Key& key) {
    static constexpr char digits[] = "0123456789abcdef";

    std::string result;
    result.reserve(32);

    for (std::uint8_t value : key) {
        result.push_back(digits[value >> 4]);
        result.push_back(digits[value & 0x0F]);
    }

    return result;
}

bool EncryptArea(
    const std::array<NcaAes128Key, NcaKeyAreaBlockCount>& plain,
    const NcaAes128Key& key,
    NcaEncryptedKeyAreaInfo& encrypted
) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

    if (!ctx) {
        return false;
    }

    std::array<std::uint8_t, 64> output{};
    int written = 0;
    int final_written = 0;

    bool ok =
        EVP_EncryptInit_ex(
            ctx,
            EVP_aes_128_ecb(),
            nullptr,
            key.data(),
            nullptr
        ) == 1 &&
        EVP_CIPHER_CTX_set_padding(ctx, 0) == 1 &&
        EVP_EncryptUpdate(
            ctx,
            output.data(),
            &written,
            reinterpret_cast<const unsigned char*>(plain.data()),
            static_cast<int>(output.size())
        ) == 1 &&
        EVP_EncryptFinal_ex(
            ctx,
            output.data() + written,
            &final_written
        ) == 1 &&
        written + final_written == 64;

    EVP_CIPHER_CTX_free(ctx);

    if (!ok) {
        return false;
    }

    encrypted.bytes = output;
    encrypted.all_zero = false;
    return true;
}

bool CreateKeyFile(std::string& path, const NcaAes128Key& key) {
    char pattern[] = "./nexora-key-area-XXXXXX";
    const int fd = mkstemp(pattern);

    if (fd < 0) {
        return false;
    }

    close(fd);
    path = pattern;

    std::ofstream file(path);
    if (!file) {
        std::remove(path.c_str());
        return false;
    }

    file << "key_area_key_application_06 = "
         << ToHex(key) << '\n';

    file.close();

    if (!file) {
        std::remove(path.c_str());
        return false;
    }

    return true;
}

void TestIntegratedKeyAreaPipeline() {
    NcaAes128Key key_area_key = {
        0x00, 0x01, 0x02, 0x03,
        0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B,
        0x0C, 0x0D, 0x0E, 0x0F
    };

    std::array<NcaAes128Key, NcaKeyAreaBlockCount> plain{};

    for (std::size_t block = 0; block < plain.size(); ++block) {
        for (std::size_t byte = 0; byte < plain[block].size(); ++byte) {
            plain[block][byte] =
                static_cast<std::uint8_t>(block * 0x20 + byte + 1);
        }
    }

    NcaEncryptedKeyAreaInfo encrypted;

    Check(
        EncryptArea(plain, key_area_key, encrypted),
        "crear fixture AES-ECB de cuatro bloques"
    );

    std::string path;

    Check(
        CreateKeyFile(path, key_area_key),
        "crear archivo temporal de clave prederivada"
    );

    if (path.empty()) {
        return;
    }

    KeyManager manager;

    const bool loaded = manager.Load(path);
    std::remove(path.c_str());

    Check(loaded, "cargar clave prederivada de prueba");

    NcaInfo nca;
    nca.key_area_encryption_key_index = 0;
    nca.key_generation_old = 7;
    nca.key_generation = 2;

    auto result = ProcessNcaKeyArea(manager, nca, encrypted);

    Check(
        result.IsReady(),
        "pipeline completa la ruta Key Area"
    );

    Check(
        result.has_master_key_generation &&
        result.master_key_generation == 6,
        "pipeline resuelve master_key_06 desde el NCA"
    );

    Check(
        result.context.category == NcaKeyAreaCategory::Application,
        "pipeline conserva categoria Application"
    );

    Check(
        result.keys == plain,
        "pipeline recupera los cuatro bloques en orden"
    );

    result.Clear();

    Check(
        result.keys[0] == NcaAes128Key{} &&
        result.keys[1] == NcaAes128Key{} &&
        result.keys[2] == NcaAes128Key{} &&
        result.keys[3] == NcaAes128Key{},
        "Clear limpia todas las claves descifradas"
    );
}

void TestRightsIdRoute() {
    KeyManager manager;

    NcaInfo nca;
    nca.key_area_encryption_key_index = 1;
    nca.rights_id[0] = 0x12;

    NcaEncryptedKeyAreaInfo area;
    area.all_zero = true;

    auto result = ProcessNcaKeyArea(manager, nca, area);

    Check(
        result.RequiresRightsId(),
        "Rights ID solicita ruta separada"
    );

    Check(
        result.context.content_key_source ==
            NcaContentKeySource::RightsId &&
        result.context.rights_id[0] == 0x12,
        "Rights ID se conserva sin descifrar Key Area"
    );

    Check(
        !result.has_master_key_generation,
        "ruta Rights ID no deriva generacion Key Area"
    );
}

void TestRejectEmptyKeyArea() {
    NcaAes128Key key = {
        0x00, 0x01, 0x02, 0x03,
        0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B,
        0x0C, 0x0D, 0x0E, 0x0F
    };

    std::string path;

    if (!CreateKeyFile(path, key)) {
        Check(false, "crear fixture para rechazo de area vacia");
        return;
    }

    KeyManager manager;
    const bool loaded = manager.Load(path);
    std::remove(path.c_str());

    NcaInfo nca;
    nca.key_area_encryption_key_index = 0;

    NcaEncryptedKeyAreaInfo area;
    area.all_zero = true;

    auto result = ProcessNcaKeyArea(manager, nca, area);

    Check(
        loaded &&
        !result.IsReady() &&
        !result.error.empty(),
        "rechaza Key Area completamente nula"
    );
}

void TestMissingPrederivedKey() {
    KeyManager manager;

    NcaInfo nca;
    nca.key_area_encryption_key_index = 0;

    NcaEncryptedKeyAreaInfo area;
    area.all_zero = false;
    area.bytes[0] = 0x01;

    auto result = ProcessNcaKeyArea(manager, nca, area);

    Check(
        !result.IsReady() &&
        result.has_master_key_generation &&
        result.master_key_generation == 0 &&
        !result.error.empty(),
        "informa cuando falta la clave necesaria"
    );
}

void TestInvalidCategory() {
    KeyManager manager;

    NcaInfo nca;
    nca.key_area_encryption_key_index = 3;

    NcaEncryptedKeyAreaInfo area;
    area.all_zero = false;

    auto result = ProcessNcaKeyArea(manager, nca, area);

    Check(
        !result.IsReady() &&
        !result.error.empty(),
        "rechaza categoria no soportada"
    );
}

}

int main() {
    TestIntegratedKeyAreaPipeline();
    TestRightsIdRoute();
    TestRejectEmptyKeyArea();
    TestMissingPrederivedKey();
    TestInvalidCategory();

    std::cout << "\nNCA KEY AREA PIPELINE: "
              << (failures == 0
                    ? "TODAS LAS PRUEBAS SUPERADAS"
                    : "HAY PRUEBAS FALLIDAS")
              << " (" << failures << " fallos)\n";

    return failures == 0 ? 0 : 1;
}
