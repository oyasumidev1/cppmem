#include <mem/ptr.h>
#include <mem/patch.h>
#include <mem/scan.h>
#include <mem/rw.h>
#include <mem/process.h>

namespace mem {

uintptr_t followPtr(const Process& proc, uintptr_t base, const std::vector<int>& offsets) {
    if (!proc.isValid()) return 0;
    uintptr_t cur = base;
    for (size_t i = 0; i < offsets.size(); ++i) {
        bool ok = false;
        cur = read<uintptr_t>(proc, cur, &ok);
        if (!ok) return 0;
        cur += static_cast<uintptr_t>(offsets[i]);
    }
    return cur;
}

uintptr_t followPtr(const Process& proc, const char* moduleName,
                    const char* sigPattern, int pointerOffset,
                    const std::vector<int>& extraOffsets) {
    auto results = aobScan(proc, moduleName, sigPattern);
    if (results.empty()) return 0;

    uintptr_t sigAddr = resolvePtr(proc, results.front());
    if (sigAddr == 0) return 0;

    sigAddr += pointerOffset;
    bool ok = false;
    uintptr_t ptr = read<uintptr_t>(proc, sigAddr, &ok);
    if (!ok) return 0;

    return followPtr(proc, ptr, extraOffsets);
}

} // namespace mem
