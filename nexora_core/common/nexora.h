#pragma once

#include <string>

namespace Nexora {

struct DeviceInfo {
    std::string name;
    std::string architecture;
    std::string gpu;
    unsigned int ram_gb;
};

const char* Version();
const char* ProjectName();
DeviceInfo GetReferenceDevice();
std::string GetStatus();

}
