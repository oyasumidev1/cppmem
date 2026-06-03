#pragma once
#include "types.h"
#include "process.h"
#include <vector>

namespace mem {

std::vector<RegionInfo> getRegions(const Process& proc,
                                    uintptr_t start = 0x0000,
                                    uintptr_t end   = 0x7FFFFFFF);

std::vector<RegionInfo> getRegions(const Process& proc, const char* moduleName);
bytes dumpRegion(const Process& proc, const RegionInfo& region);

uintptr_t pageAlignDown(uintptr_t addr);
uintptr_t pageAlignUp(uintptr_t addr, size_t pageSize = 4096);

} // namespace mem
