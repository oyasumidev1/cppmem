# cppmem

> **Language | 语言**: [English](README.md) | [中文](README_CN.md)

A lightweight C++ library for reading, writing, and analyzing process memory on Windows. Built for debugging, reverse engineering, and runtime inspection.

---

## Features

| Feature | Description |
|---------|-------------|
| **Process Handle** | Attach by process name or PID with RAII handle management |
| **Read / Write** | Template-based read/write for any data type (int, float, struct...) |
| **AOB Scan** | Pattern scan (byte signature matching with `??` wildcards) |
| **Pointer Chain** | Follow multi-level pointer chains with static + dynamic resolution |
| **Memory Regions** | Enumerate and dump memory regions |
| **Patch / NOP** | In-memory patching with automatic original-bytes backup |
| **Code Injection** | `injectJmp` / `injectCall` with shellcode alloc support |
| **PatchManager** | Named patches with enable/disable (CE ENABLE/DISABLE equivalent) |
| **Symbol Table** | Register and query named addresses |

---

## Quick Start

### 1. Include the library

```cpp
#include <mem/mem.h>
```

### 2. Attach to a process

```cpp
mem::Process proc("target.exe");
if (!proc.isValid()) {
    std::cerr << "Cannot find target.exe\n";
    return 1;
}
```

### 3. Read memory

```cpp
// Read a single value
bool ok = false;
int health = mem::read<int>(proc, 0x12345678, &ok);

// Read a string (up to 256 chars by default)
std::string name = mem::readString(proc, 0x20000000);

// Read raw bytes
mem::bytes data = mem::readBytes(proc, 0x1000, 64);
```

### 4. Write memory

```cpp
// Write a single value
mem::write(proc, 0x12345678, 999);

// Write raw bytes
mem::bytes newBytes = {0x90, 0x90, 0x90};
mem::writeBytes(proc, 0x00401000, newBytes);
```

### 5. AOB Scan

```cpp
// Search within a module (?? = wildcard)
auto results = mem::aobScan(proc, "target.exe", "48 8B 05 ?? ?? ?? ?? C3");

for (auto& r : results) {
    std::cout << "Found at: 0x" << std::hex << r.address << "\n";
}
```

### 6. Pointer Chain

```cpp
// Static base + offsets chain
uintptr_t addr = mem::followPtr(proc, 0x00400000, {0x768, 0x5560});

// Dynamic: find by byte signature first, then follow chain
uintptr_t addr = mem::followPtr(
    proc,
    "target.exe",              // module name
    "48 8B 05 ?? ?? ?? ??",   // byte signature
    3,                        // pointer offset from sig address
    {0x10, 0x20}              // extra offsets
);
```

### 7. Patch

```cpp
// Patch (auto backs up original bytes)
mem::bytes orig = mem::patch(proc, 0x00401000, {0x90, 0x90, 0x90, 0x90});

// NOP a range
mem::bytes nopped = mem::nop(proc, 0x00401000, 6);

// Restore original bytes
mem::restore(proc, 0x00401000, nopped);
```

### 8. Code Injection

```cpp
// Allocate executable memory and write shellcode
mem::AllocBlock blk = mem::alloc(proc, 4096, "INJECT", true);
mem::writeBytes(proc, blk.address, {0xC3}); // e.g. RET

// Inject JMP at target address
mem::bytes backup = mem::injectJmp(proc, 0x00401000, blk.address);

// Restore original bytes
mem::uninstallJmp(proc, 0x00401000, backup);

// Free allocated memory
mem::freeAlloc(proc, blk);
```

### 9. PatchManager (CE ENABLE/DISABLE equivalent)

```cpp
mem::PatchManager mgr;

// Register a named patch (auto backs up original bytes at address)
mgr.create(proc, "InfiniteHealth", 0x00401000, {0x90, 0x90, 0x90, 0x90});

// Enable = apply patch, Disable = restore original
mgr.enable(proc, "InfiniteHealth");
mgr.disable(proc, "InfiniteHealth");

// Cleanup on exit
mgr.clear(proc);
```

### 10. Symbol Table

```cpp
mem::registerSymbol("GAME_BASE", 0x00400000);
mem::registerSymbol("PLAYER_HP", 0x12345678);

std::cout << "Base: 0x" << std::hex << mem::getSymbol("GAME_BASE") << "\n";
mem::unregisterSymbol("GAME_BASE");
```

---

## Build

### MSYS2 / MinGW (Recommended)

```bash
build.bat
```

### Manual

```bash
g++ -std=c++17 -O2 -static -finput-charset=utf-8 -Iinclude ^
    -o cppmem_test.exe ^
    src/mem_process.cpp src/mem_rw.cpp src/mem_regions.cpp src/mem_scan.cpp src/mem_ptr.cpp ^
    src/mem_patch.cpp test/test.cpp
```

### CMake

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

---

## Project Structure

```
cppmem/
├── include/
│   └── mem/
│       ├── mem.h        # Unified header (include this one)
│       ├── types.h      # Base types: bytes, ModuleInfo, RegionInfo, ScanResult
│       ├── process.h    # Process handle management
│       ├── rw.h         # Read/write primitives (templates)
│       ├── regions.h    # Memory region enumeration
│       ├── scan.h       # AOB pattern scanning
│       ├── ptr.h        # Pointer chain following
│       └── patch.h      # Patching, injection, alloc, PatchManager
├── src/
│   ├── mem_process.cpp
│   ├── mem_rw.cpp
│   ├── mem_regions.cpp
│   ├── mem_scan.cpp
│   ├── mem_ptr.cpp
│   └── mem_patch.cpp
├── test/
│   └── test.cpp         # Interactive REPL demo
├── CMakeLists.txt
└── build.bat
```

---

## API Reference

### Core Types

| Type | Description |
|------|-------------|
| `mem::Process` | Process handle wrapper (RAII) |
| `mem::bytes` | `std::vector<unsigned char>` |
| `mem::ModuleInfo` | `{name, base, end, size}` |
| `mem::RegionInfo` | `{baseAddress, protect, readable, writable, executable, ...}` |
| `mem::ScanResult` | `{address, originalBytes}` |

### Read / Write

| Function | Description |
|----------|-------------|
| `mem::read<T>(proc, addr, &ok)` | Read value of type T |
| `mem::write<T>(proc, addr, val)` | Write value of type T |
| `mem::readBytes(proc, addr, size)` | Read raw bytes |
| `mem::writeBytes(proc, addr, data)` | Write raw bytes |
| `mem::readString(proc, addr, maxLen)` | Read null-terminated string |

### Scan

| Function | Description |
|----------|-------------|
| `mem::aobScan(proc, start, end, pattern)` | Scan all matches in range |
| `mem::aobScan(proc, moduleName, pattern)` | Scan within a module |
| `mem::aobScanFirst(proc, start, end, pattern)` | First match only |
| `mem::resolvePtr(proc, result)` | Resolve instruction operand to address |
| `mem::patternToMask(pattern, &bytes)` | Parse pattern string |

### Pointer

| Function | Description |
|----------|-------------|
| `mem::followPtr(proc, base, offsets)` | Follow pointer chain from static base |
| `mem::followPtr(proc, module, sig, offset, extra)` | Find by sig then follow chain |

### Patch

| Function | Description |
|----------|-------------|
| `mem::patch(proc, addr, newBytes)` | Patch bytes (auto backs up original) |
| `mem::nop(proc, addr, length)` | NOP a range |
| `mem::restore(proc, addr, original)` | Restore original bytes |

### Injection

| Function | Description |
|----------|-------------|
| `mem::alloc(proc, size, name, executable)` | Allocate memory in target process |
| `mem::freeAlloc(proc, block)` | Free allocated memory |
| `mem::injectJmp(proc, from, to)` | Write JMP instruction |
| `mem::injectCall(proc, from, to)` | Write CALL instruction |
| `mem::uninstallJmp(proc, from, original)` | Restore original bytes |
| `mem::uninstallCall(proc, from, original)` | Restore original bytes |

### PatchManager

| Function | Description |
|----------|-------------|
| `mgr.create(proc, name, addr, bytes)` | Register a named patch |
| `mgr.enable(proc, name)` | Apply patch |
| `mgr.disable(proc, name)` | Restore original |
| `mgr.enableAll(proc)` | Apply all patches |
| `mgr.disableAll(proc)` | Restore all patches |
| `mgr.find(name)` | Find patch by name |
| `mgr.remove(proc, name)` | Remove and free |
| `mgr.clear(proc)` | Remove all |

### Symbol Table

| Function | Description |
|----------|-------------|
| `mem::registerSymbol(name, addr)` | Register a named address |
| `mem::unregisterSymbol(name)` | Unregister |
| `mem::getSymbol(name)` | Get address by name |
| `mem::hasSymbol(name)` | Check existence |
| `mem::clearSymbols()` | Clear all |

---

## License

MIT License — free to use in personal and commercial projects.
