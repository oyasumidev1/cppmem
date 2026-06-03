#pragma once
#include "types.h"
#include "process.h"
#include <vector>
#include <string>

namespace mem {

std::vector<ScanResult> aobScan(const Process& proc,
                                 uintptr_t start, uintptr_t end,
                                 const char* pattern);

std::vector<ScanResult> aobScan(const Process& proc,
                                 const char* moduleName,
                                 const char* pattern);

ScanResult aobScanFirst(const Process& proc,
                         uintptr_t start, uintptr_t end,
                         const char* pattern);

uintptr_t resolvePtr(const Process& proc, const ScanResult& result);

std::string patternToMask(const char* pattern, bytes* outBytes = nullptr);

} // namespace mem
