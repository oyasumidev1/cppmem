#pragma once
#include "types.h"
#include "process.h"
#include <vector>
#include <string>

namespace mem {

bool readRaw(const Process& proc, uintptr_t address, void* buffer, size_t size);
bytes readBytes(const Process& proc, uintptr_t address, size_t size);

template <typename T>
T read(const Process& proc, uintptr_t address, bool* ok = nullptr);

size_t writeRaw(const Process& proc, uintptr_t address, const void* data, size_t size);
size_t writeBytes(const Process& proc, uintptr_t address, const void* data, size_t size);
size_t writeBytes(const Process& proc, uintptr_t address, const bytes& data);

template <typename T>
size_t write(const Process& proc, uintptr_t address, T value);

std::string readString(const Process& proc, uintptr_t address, size_t maxLen = 256);

} // namespace mem

// Template implementations
namespace mem {

template <typename T>
T read(const Process& proc, uintptr_t address, bool* ok) {
    T value{};
    if (!readRaw(proc, address, &value, sizeof(T))) {
        if (ok) *ok = false;
        return T{};
    }
    if (ok) *ok = true;
    return value;
}

template <typename T>
size_t write(const Process& proc, uintptr_t address, T value) {
    return writeRaw(proc, address, &value, sizeof(T));
}

} // namespace mem
