#pragma once
#include "types.h"
#include "process.h"
#include <vector>

namespace mem {

uintptr_t followPtr(const Process& proc, uintptr_t base, const std::vector<int>& offsets);

uintptr_t followPtr(const Process& proc, const char* moduleName,
                    const char* sigPattern, int pointerOffset,
                    const std::vector<int>& extraOffsets = {});

} // namespace mem
