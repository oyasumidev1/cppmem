#pragma once
#include "types.h"
#include "process.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>

namespace mem {

bytes patch(const Process& proc, uintptr_t address, const bytes& newBytes);
size_t restore(const Process& proc, uintptr_t address, const bytes& original);
bytes nop(const Process& proc, uintptr_t address, size_t length);

/* ========== Allocator (CE alloc equivalent) ========== */

struct AllocBlock {
    uintptr_t address = 0;
    size_t    size    = 0;
    std::string name;
    bool       executable = false;
};

AllocBlock alloc(const Process& proc, size_t size, const char* name = nullptr, bool executable = true);
void       freeAlloc(const Process& proc, const AllocBlock& block);

uintptr_t allocNear(const Process& proc, uintptr_t nearAddr, size_t size,
                    const char* name = nullptr);

/* ========== Symbol Table ========== */

void registerSymbol(const char* name, uintptr_t address);
void unregisterSymbol(const char* name);
uintptr_t getSymbol(const char* name);
bool      hasSymbol(const char* name);
void clearSymbols();

/* ========== Code Injection ========== */

bytes injectJmp(const Process& proc, uintptr_t from, uintptr_t to);
bytes injectCall(const Process& proc, uintptr_t from, uintptr_t to);

void uninstallJmp(const Process& proc, uintptr_t from, const bytes& original);
void uninstallCall(const Process& proc, uintptr_t from, const bytes& original);

/* ========== Patch Manager (CE ENABLE/DISABLE equivalent) ========== */

struct PatchEntry {
    std::string  name;
    uintptr_t    address      = 0;
    bytes        original;
    bytes        patched;
    bool         enabled      = false;
    AllocBlock   allocBlock;
};

class PatchManager {
public:
    PatchManager() = default;
    ~PatchManager();

    PatchManager(const PatchManager&)            = delete;
    PatchManager& operator=(const PatchManager&) = delete;
    PatchManager(PatchManager&&)                 = delete;
    PatchManager& operator=(PatchManager&&)     = delete;

    void create(const Process& proc,
                const char* name,
                uintptr_t address,
                const bytes& newBytes);

    void createWithAlloc(const Process& proc,
                          const char* name,
                          uintptr_t address,
                          const bytes& newBytes,
                          const bytes& codeToAlloc,
                          uintptr_t jmpFrom,
                          uintptr_t allocNearHint = 0);

    bool enable(const Process& proc, const char* name);
    bool disable(const Process& proc, const char* name);

    bool enableAll(const Process& proc);
    bool disableAll(const Process& proc);

    PatchEntry* find(const char* name);
    void remove(const Process& proc, const char* name);
    void clear(const Process& proc);

private:
    std::vector<PatchEntry>  patches_;
};

} // namespace mem
