#include <mem/regions.h>
#include <mem/process.h>
#include <mem/rw.h>

namespace mem {

std::vector<RegionInfo> getRegions(const Process& proc, uintptr_t start, uintptr_t end) {
    std::vector<RegionInfo> regions;
    if (!proc.isValid()) return regions;

    MEMORY_BASIC_INFORMATION mbi{};
    uint8_t* p = reinterpret_cast<uint8_t*>(start);

    while (p < reinterpret_cast<uint8_t*>(end) &&
           ::VirtualQueryEx(proc.handle(), p, &mbi, sizeof(mbi))) {

        RegionInfo ri{};
        ri.baseAddress        = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        ri.allocationBase     = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
        ri.allocationProtect = mbi.AllocationProtect;
        ri.regionSize        = mbi.RegionSize;
        ri.protect           = mbi.Protect;
        ri.type              = mbi.Type;

        ri.readable   = (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE |
                                        PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                                        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
        ri.writable   = (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY |
                                        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
        ri.executable = (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ |
                                        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;

        regions.push_back(ri);

        p += mbi.RegionSize;
        if (ri.baseAddress + ri.regionSize < ri.baseAddress) break;
    }
    return regions;
}

std::vector<RegionInfo> getRegions(const Process& proc, const char* moduleName) {
    for (const auto& m : proc.modules()) {
        if (_stricmp(m.name.c_str(), moduleName) == 0) {
            return getRegions(proc, m.base, m.end);
        }
    }
    return {};
}

bytes dumpRegion(const Process& proc, const RegionInfo& region) {
    if (!region.readable) return {};
    return readBytes(proc, region.baseAddress, region.regionSize);
}

uintptr_t pageAlignDown(uintptr_t addr) {
    return addr & ~(static_cast<uintptr_t>(4095));
}

uintptr_t pageAlignUp(uintptr_t addr, size_t pageSize) {
    return (addr + pageSize - 1) & ~(static_cast<uintptr_t>(pageSize - 1));
}

} // namespace mem
