#include <mem/rw.h>
#include <mem/process.h>

namespace mem {

bool readRaw(const Process& proc, uintptr_t address, void* buffer, size_t size) {
    if (!proc.isValid() || !buffer || size == 0) return false;
    SIZE_T numRead = 0;
    return ::ReadProcessMemory(proc.handle(), reinterpret_cast<LPCVOID>(address),
                               buffer, size, &numRead) && numRead == size;
}

bytes readBytes(const Process& proc, uintptr_t address, size_t size) {
    bytes buf(size);
    if (!readRaw(proc, address, buf.data(), size)) {
        buf.clear();
    }
    return buf;
}

size_t writeRaw(const Process& proc, uintptr_t address, const void* data, size_t size) {
    if (!proc.isValid() || !data || size == 0) return 0;
    SIZE_T written = 0;
    ::WriteProcessMemory(proc.handle(), reinterpret_cast<LPVOID>(address),
                         data, size, &written);
    return written;
}

size_t writeBytes(const Process& proc, uintptr_t address, const void* data, size_t size) {
    return writeRaw(proc, address, data, size);
}

size_t writeBytes(const Process& proc, uintptr_t address, const bytes& data) {
    return writeRaw(proc, address, data.data(), data.size());
}

std::string readString(const Process& proc, uintptr_t address, size_t maxLen) {
    if (!proc.isValid() || address == 0) return {};
    std::string result;
    result.reserve(maxLen);
    for (size_t i = 0; i < maxLen; ++i) {
        char c = read<char>(proc, address + i, nullptr);
        if (c == '\0') break;
        result += c;
    }
    return result;
}

} // namespace mem
