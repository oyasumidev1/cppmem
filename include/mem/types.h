#pragma once

#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

namespace mem {

using bytes = std::vector<unsigned char>;

struct ModuleInfo {
    std::string name;
    uintptr_t   base = 0;
    uintptr_t   end  = 0;
    size_t      size = 0;
};

struct RegionInfo {
    uintptr_t baseAddress       = 0;
    uintptr_t allocationBase   = 0;
    uintptr_t allocationProtect= 0;
    uintptr_t regionSize       = 0;
    uintptr_t protect          = 0;
    DWORD     type             = 0;
    bool      readable   = false;
    bool      writable   = false;
    bool      executable = false;
};

struct ScanResult {
    uintptr_t address;
    bytes     originalBytes;
};

} // namespace mem
