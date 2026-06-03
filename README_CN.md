> **语言 Language**: [English](README.md) | [中文](README_CN.md)

一款轻量级的 Windows 进程内存读写与分析 C++ 库。适用于调试、逆向工程和运行时分析。

---

## 功能特性

| 功能 | 描述 |
|------|------|
| **进程句柄** | 通过进程名或 PID 附加，RAII 句柄管理 |
| **读写操作** | 模板化读写，支持任意数据类型（int、float、struct...） |
| **AOB 扫描** | 字节特征码扫描（`??` 通配符） |
| **指针链追踪** | 多级指针链追踪，支持静态签名和动态解析 |
| **内存区域** | 枚举和转储内存区域 |
| **Patch / NOP** | 内存补丁，自动备份原始字节 |
| **代码注入** | `injectJmp` / `injectCall`，支持 shellcode alloc |
| **PatchManager** | 命名补丁，启用/禁用切换（CE ENABLE/DISABLE 等效） |
| **符号表** | 注册和查询命名地址 |

---

## 快速上手

### 1. 引入头文件

```cpp
#include <mem/mem.h>
```

### 2. 附加到进程

```cpp
mem::Process proc("target.exe");
if (!proc.isValid()) {
    std::cerr << "无法找到 target.exe\n";
    return 1;
}
```

### 3. 读取内存

```cpp
// 读取单个值
bool ok = false;
int health = mem::read<int>(proc, 0x12345678, &ok);

// 读取字符串（默认最多 256 字符）
std::string name = mem::readString(proc, 0x20000000);

// 读取原始字节
mem::bytes data = mem::readBytes(proc, 0x1000, 64);
```

### 4. 写入内存

```cpp
// 写入单个值
mem::write(proc, 0x12345678, 999);

// 写入原始字节
mem::bytes newBytes = {0x90, 0x90, 0x90};
mem::writeBytes(proc, 0x00401000, newBytes);
```

### 5. AOB 扫描

```cpp
// 在模块内搜索（?? = 通配符）
auto results = mem::aobScan(proc, "target.exe", "48 8B 05 ?? ?? ?? ?? C3");

for (auto& r : results) {
    std::cout << "地址: 0x" << std::hex << r.address << "\n";
}
```

### 6. 指针链追踪

```cpp
// 静态基址 + 偏移链
uintptr_t addr = mem::followPtr(proc, 0x00400000, {0x768, 0x5560});

// 动态定位：先用签名找到基址，再追踪指针链
uintptr_t addr = mem::followPtr(
    proc,
    "target.exe",              // 模块名
    "48 8B 05 ?? ?? ?? ??",  // 字节签名
    3,                        // 签名地址处的指针偏移
    {0x10, 0x20}             // 额外偏移
);
```

### 7. 内存补丁

```cpp
// Patch（自动备份原始字节）
mem::bytes orig = mem::patch(proc, 0x00401000, {0x90, 0x90, 0x90, 0x90});

// NOP 一段
mem::bytes nopped = mem::nop(proc, 0x00401000, 6);

// 还原原始字节
mem::restore(proc, 0x00401000, nopped);
```

### 8. 代码注入

```cpp
// 在目标进程分配可执行内存并写入 shellcode
mem::AllocBlock blk = mem::alloc(proc, 4096, "INJECT", true);
mem::writeBytes(proc, blk.address, {0xC3}); // 例如 RET

// 在目标地址注入 JMP
mem::bytes backup = mem::injectJmp(proc, 0x00401000, blk.address);

// 还原原始字节
mem::uninstallJmp(proc, 0x00401000, backup);

// 释放分配的内存
mem::freeAlloc(proc, blk);
```

### 9. PatchManager（CE ENABLE/DISABLE 等效）

```cpp
mem::PatchManager mgr;

// 注册命名补丁（自动备份地址处的原始字节）
mgr.create(proc, "InfiniteHealth", 0x00401000, {0x90, 0x90, 0x90, 0x90});

// 启用 = 应用补丁，禁用 = 还原原始
mgr.enable(proc, "InfiniteHealth");
mgr.disable(proc, "InfiniteHealth");

// 退出时清理
mgr.clear(proc);
```

### 10. 符号表

```cpp
mem::registerSymbol("GAME_BASE", 0x00400000);
mem::registerSymbol("PLAYER_HP", 0x12345678);

std::cout << "Base: 0x" << std::hex << mem::getSymbol("GAME_BASE") << "\n";
mem::unregisterSymbol("GAME_BASE");
```

---

## 编译

### MSYS2 / MinGW（推荐）

```bash
build.bat
```

### 手动编译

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

## 项目结构

```
cppmem/
├── include/
│   └── mem/
│       ├── mem.h        # 统一头文件（只需引入此文件）
│       ├── types.h      # 基础类型：bytes, ModuleInfo, RegionInfo, ScanResult
│       ├── process.h    # 进程句柄管理
│       ├── rw.h         # 读写原语（模板实现）
│       ├── regions.h    # 内存区域枚举
│       ├── scan.h       # AOB 特征码扫描
│       ├── ptr.h        # 指针链追踪
│       └── patch.h      # 补丁、注入、alloc、PatchManager
├── src/
│   ├── mem_process.cpp
│   ├── mem_rw.cpp
│   ├── mem_regions.cpp
│   ├── mem_scan.cpp
│   ├── mem_ptr.cpp
│   └── mem_patch.cpp
├── test/
│   └── test.cpp         # 交互式 REPL 演示
├── CMakeLists.txt
└── build.bat
```

---

## API 参考

### 核心类型

| 类型 | 描述 |
|------|------|
| `mem::Process` | 进程句柄封装（RAII） |
| `mem::bytes` | `std::vector<unsigned char>` |
| `mem::ModuleInfo` | `{name, base, end, size}` |
| `mem::RegionInfo` | `{baseAddress, protect, readable, writable, executable, ...}` |
| `mem::ScanResult` | `{address, originalBytes}` |

### 读写

| 函数 | 描述 |
|------|------|
| `mem::read<T>(proc, addr, &ok)` | 读取 T 类型值 |
| `mem::write<T>(proc, addr, val)` | 写入 T 类型值 |
| `mem::readBytes(proc, addr, size)` | 读取原始字节 |
| `mem::writeBytes(proc, addr, data)` | 写入原始字节 |
| `mem::readString(proc, addr, maxLen)` | 读取字符串 |

### 扫描

| 函数 | 描述 |
|------|------|
| `mem::aobScan(proc, start, end, pattern)` | 在范围内扫描所有匹配 |
| `mem::aobScan(proc, moduleName, pattern)` | 在模块内扫描 |
| `mem::aobScanFirst(proc, start, end, pattern)` | 只返回第一个匹配 |
| `mem::resolvePtr(proc, result)` | 解析指令操作数为地址 |
| `mem::patternToMask(pattern, &bytes)` | 解析特征码字符串 |

### 指针

| 函数 | 描述 |
|------|------|
| `mem::followPtr(proc, base, offsets)` | 从静态基址追踪指针链 |
| `mem::followPtr(proc, module, sig, offset, extra)` | 先用签名定位再追踪 |

### 补丁

| 函数 | 描述 |
|------|------|
| `mem::patch(proc, addr, newBytes)` | 补丁（自动备份原始字节） |
| `mem::nop(proc, addr, length)` | NOP 一段字节 |
| `mem::restore(proc, addr, original)` | 还原原始字节 |

### 注入

| 函数 | 描述 |
|------|------|
| `mem::alloc(proc, size, name, executable)` | 在目标进程分配内存 |
| `mem::freeAlloc(proc, block)` | 释放分配的内存 |
| `mem::injectJmp(proc, from, to)` | 写入 JMP 指令 |
| `mem::injectCall(proc, from, to)` | 写入 CALL 指令 |
| `mem::uninstallJmp(proc, from, original)` | 还原原始字节 |
| `mem::uninstallCall(proc, from, original)` | 还原原始字节 |

### PatchManager

| 函数 | 描述 |
|------|------|
| `mgr.create(proc, name, addr, bytes)` | 注册命名补丁 |
| `mgr.enable(proc, name)` | 应用补丁 |
| `mgr.disable(proc, name)` | 还原原始 |
| `mgr.enableAll(proc)` | 应用所有补丁 |
| `mgr.disableAll(proc)` | 还原所有补丁 |
| `mgr.find(name)` | 按名称查找补丁 |
| `mgr.remove(proc, name)` | 移除并释放 |
| `mgr.clear(proc)` | 移除全部 |

### 符号表

| 函数 | 描述 |
|------|------|
| `mem::registerSymbol(name, addr)` | 注册命名地址 |
| `mem::unregisterSymbol(name)` | 取消注册 |
| `mem::getSymbol(name)` | 按名称获取地址 |
| `mem::hasSymbol(name)` | 检查是否存在 |
| `mem::clearSymbols()` | 清除全部 |

---

## 许可证

MIT License — 可免费用于个人和商业项目。
