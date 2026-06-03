#include <mem/scan.h>
#include <mem/rw.h>
#include <mem/process.h>
#include <cstring>
#include <vector>

namespace {

bool matchMask(const unsigned char* data, const unsigned char* pattern,
               const char* mask, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        if (mask[i] == 'x' && data[i] != pattern[i])
            return false;
    }
    return true;
}

} // namespace

namespace mem {

std::vector<ScanResult> aobScan(const Process& proc,
                                 uintptr_t start, uintptr_t end,
                                 const char* pattern) {
    std::vector<ScanResult> results;

    bytes sigBytes;
    std::string mask = patternToMask(pattern, &sigBytes);
    if (sigBytes.empty() || mask.empty()) return results;

    const size_t scanSize = 4096;
    const size_t patternLen = sigBytes.size();

    for (uintptr_t addr = start; addr + patternLen <= end; addr += scanSize) {
        size_t chunkSize = scanSize;
        if (addr + chunkSize > end)
            chunkSize = static_cast<size_t>(end - addr);
        if (addr + patternLen + chunkSize > end)
            chunkSize = static_cast<size_t>(end - addr - patternLen);

        bytes chunk = readBytes(proc, addr, chunkSize + patternLen);
        if (chunk.size() < patternLen) break;

        for (size_t i = 0; i + patternLen <= chunk.size(); ++i) {
            if (matchMask(chunk.data() + i, sigBytes.data(),
                          mask.c_str(), patternLen)) {
                ScanResult sr;
                sr.address = addr + i;
                sr.originalBytes = bytes(sigBytes.begin(), sigBytes.end());
                results.push_back(sr);
            }
        }
    }
    return results;
}

std::vector<ScanResult> aobScan(const Process& proc,
                                 const char* moduleName,
                                 const char* pattern) {
    for (const auto& m : proc.modules()) {
        if (_stricmp(m.name.c_str(), moduleName) == 0) {
            return aobScan(proc, m.base, m.end, pattern);
        }
    }
    return {};
}

ScanResult aobScanFirst(const Process& proc,
                         uintptr_t start, uintptr_t end,
                         const char* pattern) {
    auto results = aobScan(proc, start, end, pattern);
    return results.empty() ? ScanResult{} : results.front();
}

uintptr_t resolvePtr(const Process& proc, const ScanResult& result) {
    if (!proc.isValid()) return 0;

    bytes current = readBytes(proc, result.address, result.originalBytes.size());
    if (current.size() != result.originalBytes.size()) return 0;

    uintptr_t base = result.address;
    for (size_t i = 0; i < current.size(); ++i) {
        if (current[i] == result.originalBytes[i])
            continue;
        base += i;
        if (i + 4 <= current.size()) {
            uint32_t disp = *reinterpret_cast<uint32_t*>(&current[i]);
            return base + 4 + static_cast<int32_t>(disp);
        }
        return base;
    }
    return result.address;
}

std::string patternToMask(const char* pattern, bytes* outBytes) {
    if (!pattern) return {};

    std::string mask;
    bytes bytes_out;

    const char* p = pattern;
    while (*p) {
        if (*p == ' ' || *p == '\t') { ++p; continue; }
        if (*p == '?') {
            if (p[1] == '?') ++p;
            mask += '?';
            bytes_out.push_back(0);
            ++p;
            continue;
        }
        if (isxdigit(static_cast<unsigned char>(*p))) {
            char buf[3] = {p[0], p[1], 0};
            unsigned int byte = 0;
            if (sscanf_s(buf, "%x", &byte) == 1) {
                mask += 'x';
                bytes_out.push_back(static_cast<unsigned char>(byte));
                ++p;
                if (*p && isxdigit(static_cast<unsigned char>(*p))) ++p;
            } else {
                ++p;
            }
            continue;
        }
        ++p;
    }
    if (outBytes) *outBytes = bytes_out;
    return mask;
}

} // namespace mem
