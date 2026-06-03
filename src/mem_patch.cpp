#include <mem/patch.h>
#include <mem/rw.h>
#include <mem/process.h>
#include <memoryapi.h>
#include <processthreadsapi.h>

namespace mem {

/* ========== Internal helpers ========== */

static bool makeWritable(const Process& proc, uintptr_t address, size_t size) {
    DWORD oldProtect = 0;
    return ::VirtualProtectEx(proc.handle(), reinterpret_cast<LPVOID>(address),
                               size, PAGE_READWRITE, &oldProtect) != 0;
}

/* ========== patch / restore / nop ========== */

bytes patch(const Process& proc, uintptr_t address, const bytes& newBytes) {
    bytes original = readBytes(proc, address, newBytes.size());
    if (original.size() != newBytes.size()) return {};
    if (!makeWritable(proc, address, newBytes.size())) return {};
    writeBytes(proc, address, newBytes);
    return original;
}

size_t restore(const Process& proc, uintptr_t address, const bytes& original) {
    if (original.empty()) return 0;
    if (!makeWritable(proc, address, original.size())) return 0;
    return writeBytes(proc, address, original);
}

bytes nop(const Process& proc, uintptr_t address, size_t length) {
    std::vector<unsigned char> nopBytes(length, 0x90);
    return patch(proc, address, nopBytes);
}

/* ========== Allocator ========== */

AllocBlock alloc(const Process& proc, size_t size, const char* name, bool executable) {
    AllocBlock blk{};
    if (!proc.isValid()) return blk;

    uintptr_t addr = reinterpret_cast<uintptr_t>(
        ::VirtualAllocEx(proc.handle(), nullptr, size,
                          MEM_COMMIT | MEM_RESERVE,
                          executable ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE));
    if (!addr) return blk;

    blk.address    = addr;
    blk.size       = size;
    blk.executable = executable;
    if (name) blk.name = name;
    return blk;
}

void freeAlloc(const Process& proc, const AllocBlock& block) {
    if (!proc.isValid() || block.address == 0) return;
    ::VirtualFreeEx(proc.handle(), reinterpret_cast<LPVOID>(block.address),
                    0, MEM_RELEASE);
}

uintptr_t allocNear(const Process& proc, uintptr_t /*nearAddr*/, size_t size, const char* name) {
    AllocBlock blk = alloc(proc, size, name, true);
    return blk.address;
}

/* ========== Symbol Table ========== */

static std::unordered_map<std::string, uintptr_t>& symTable() {
    static std::unordered_map<std::string, uintptr_t> table;
    return table;
}

void registerSymbol(const char* name, uintptr_t address) {
    if (name) symTable()[name] = address;
}

void unregisterSymbol(const char* name) {
    if (name) symTable().erase(name);
}

uintptr_t getSymbol(const char* name) {
    if (!name) return 0;
    auto it = symTable().find(name);
    return (it != symTable().end()) ? it->second : 0;
}

bool hasSymbol(const char* name) {
    return name && symTable().find(name) != symTable().end();
}

void clearSymbols() {
    symTable().clear();
}

/* ========== Code Injection ========== */

bytes injectJmp(const Process& proc, uintptr_t from, uintptr_t to) {
    bytes original = readBytes(proc, from, 5);
    if (original.size() != 5) return {};

    if (!makeWritable(proc, from, 5)) return {};

    int64_t disp = static_cast<int64_t>(to) - static_cast<int64_t>(from + 5);
    unsigned char code[5] = {
        0xE9,
        static_cast<unsigned char>((disp >>  0) & 0xFF),
        static_cast<unsigned char>((disp >>  8) & 0xFF),
        static_cast<unsigned char>((disp >> 16) & 0xFF),
        static_cast<unsigned char>((disp >> 24) & 0xFF),
    };
    writeBytes(proc, from, code, 5);
    return original;
}

bytes injectCall(const Process& proc, uintptr_t from, uintptr_t to) {
    bytes original = readBytes(proc, from, 5);
    if (original.size() != 5) return {};

    if (!makeWritable(proc, from, 5)) return {};

    int64_t disp = static_cast<int64_t>(to) - static_cast<int64_t>(from + 5);
    unsigned char code[5] = {
        0xE8,
        static_cast<unsigned char>((disp >>  0) & 0xFF),
        static_cast<unsigned char>((disp >>  8) & 0xFF),
        static_cast<unsigned char>((disp >> 16) & 0xFF),
        static_cast<unsigned char>((disp >> 24) & 0xFF),
    };
    writeBytes(proc, from, code, 5);
    return original;
}

void uninstallJmp(const Process& proc, uintptr_t from, const bytes& original) {
    if (original.size() == 5)
        restore(proc, from, original);
}

void uninstallCall(const Process& proc, uintptr_t from, const bytes& original) {
    if (original.size() == 5)
        restore(proc, from, original);
}

/* ========== PatchManager ========== */

PatchManager::~PatchManager() {
    patches_.clear();
}

void PatchManager::create(const Process& proc,
                          const char* name,
                          uintptr_t address,
                          const bytes& newBytes) {
    PatchEntry entry{};
    entry.name      = name ? name : "";
    entry.address   = address;
    entry.original  = readBytes(proc, address, newBytes.size());
    entry.patched   = newBytes;
    entry.enabled   = false;
    patches_.push_back(std::move(entry));
}

void PatchManager::createWithAlloc(const Process& proc,
                                    const char* name,
                                    uintptr_t address,
                                    const bytes& /*newBytes*/,
                                    const bytes& codeToAlloc,
                                    uintptr_t jmpFrom,
                                    uintptr_t /*allocNearHint*/) {
    PatchEntry entry{};
    entry.name    = name ? name : "";
    entry.address = address;

    AllocBlock blk = alloc(proc, codeToAlloc.size(), name, true);
    if (!blk.address) return;

    writeBytes(proc, blk.address, codeToAlloc);
    registerSymbol(name, blk.address);

    entry.allocBlock = blk;
    entry.original    = readBytes(proc, jmpFrom, 5);
    entry.patched     = injectJmp(proc, jmpFrom, blk.address);
    entry.enabled     = false;
    patches_.push_back(std::move(entry));
}

bool PatchManager::enable(const Process& proc, const char* name) {
    PatchEntry* e = find(name);
    if (!e || e->enabled) return false;

    if (e->allocBlock.address) {
        makeWritable(proc, e->address, e->original.size());
        writeBytes(proc, e->address, e->original);
        e->original = readBytes(proc, e->address, e->original.size());
        bytes jmpBackup = injectJmp(proc, e->address, e->allocBlock.address);
        if (!jmpBackup.empty()) {
            e->original = jmpBackup;
        }
    } else {
        makeWritable(proc, e->address, e->patched.size());
        writeBytes(proc, e->address, e->patched);
    }
    e->enabled = true;
    return true;
}

bool PatchManager::disable(const Process& proc, const char* name) {
    PatchEntry* e = find(name);
    if (!e || !e->enabled) return false;

    restore(proc, e->address, e->original);
    e->enabled = false;
    return true;
}

bool PatchManager::enableAll(const Process& proc) {
    bool ok = true;
    for (auto& e : patches_)
        if (!enable(proc, e.name.c_str())) ok = false;
    return ok;
}

bool PatchManager::disableAll(const Process& proc) {
    bool ok = true;
    for (auto& e : patches_)
        if (!disable(proc, e.name.c_str())) ok = false;
    return ok;
}

PatchEntry* PatchManager::find(const char* name) {
    if (!name) return nullptr;
    for (auto& e : patches_) {
        if (e.name == name) return &e;
    }
    return nullptr;
}

void PatchManager::remove(const Process& proc, const char* name) {
    disable(proc, name);
    PatchEntry* e = find(name);
    if (e && e->allocBlock.address)
        freeAlloc(proc, e->allocBlock);
    unregisterSymbol(name);
    for (auto it = patches_.begin(); it != patches_.end(); ) {
        if (it->name == name) it = patches_.erase(it);
        else ++it;
    }
}

void PatchManager::clear(const Process& proc) {
    disableAll(proc);
    for (auto& e : patches_) {
        if (e.allocBlock.address)
            freeAlloc(proc, e.allocBlock);
        if (!e.name.empty())
            unregisterSymbol(e.name.c_str());
    }
    patches_.clear();
}

} // namespace mem
