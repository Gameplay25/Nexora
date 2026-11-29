#include "nexora.h"

namespace Nexora {

const char* Version() {
    return "0.0.1";
}

const char* ProjectName() {
    return "NEXORA";
}

DeviceInfo GetReferenceDevice() {
    return {
        "OnePlus 10 Pro 5G",
        "ARM64",
        "Adreno 730",
        8
    };
}

std::string GetStatus() {
    return "NEXORA core initialized";
}

}
