#pragma once

/**
 * mem - C++ Memory Debugging Toolkit
 *
 * A lightweight library for reading, writing, and analyzing process memory
 * on Windows. Useful for debugging, reverse engineering, and runtime inspection.
 *
 * Usage:
 *   #include <mem/mem.h>
 *   mem::Process proc("target.exe");
 *   auto val = mem::read<int>(proc, 0x12345678);
 *
 * Sub-modules:
 *   mem/types.h   - Base types (ModuleInfo, RegionInfo, ScanResult, bytes)
 *   mem/process.h - Process handle management (RAII)
 *   mem/rw.h      - Read/write primitives (read, write, readBytes, writeBytes)
 *   mem/regions.h - Memory region enumeration and dumping
 *   mem/scan.h    - AOB pattern scanning and signature matching
 *   mem/ptr.h     - Pointer chain following
 *   mem/patch.h   - Memory patching helpers (patch, nop, restore)
 */

#include "types.h"
#include "process.h"
#include "rw.h"
#include "regions.h"
#include "scan.h"
#include "ptr.h"
#include "patch.h"
