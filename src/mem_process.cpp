#include <mem/process.h>
#include <tlhelp32.h>
#include <cstring>

namespace mem {

Process::Process() : hProcess_(nullptr), pid_(0) {}

Process::Process(DWORD pid) : hProcess_(nullptr), pid_(0) {
    attach(pid);
}

Process::Process(const char* procName) : hProcess_(nullptr), pid_(0) {
    attach(procName);
}

Process::~Process() {
    closeHandle_();
}

void Process::closeHandle_() {
    if (hProcess_ && hProcess_ != INVALID_HANDLE_VALUE) {
        ::CloseHandle(hProcess_);
        hProcess_ = nullptr;
        pid_ = 0;
        modules_.clear();
    }
}

bool Process::isValid() const {
    return hProcess_ != nullptr && hProcess_ != INVALID_HANDLE_VALUE;
}

HANDLE Process::handle() const {
    return hProcess_;
}

DWORD Process::pid() const {
    return pid_;
}

bool Process::attach(DWORD pid) {
    closeHandle_();
    pid_ = pid;
    hProcess_ = ::OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProcess_) {
        hProcess_ = ::OpenProcess(
            PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION |
            PROCESS_QUERY_INFORMATION | PROCESS_SUSPEND_RESUME,
            FALSE, pid);
    }
    if (!hProcess_) return false;
    loadModules_();
    return true;
}

bool Process::attach(const char* procName) {
    HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    for (BOOL ok = ::Process32FirstW(snap, &pe); ok; ok = ::Process32NextW(snap, &pe)) {
        char nameBuf[MAX_PATH];
        WideCharToMultiByte(CP_UTF8, 0, pe.szExeFile, -1,
                            nameBuf, sizeof(nameBuf), nullptr, nullptr);
        if (_stricmp(nameBuf, procName) == 0) {
            ::CloseHandle(snap);
            return attach(pe.th32ProcessID);
        }
    }
    ::CloseHandle(snap);
    return false;
}

void Process::refreshModules() {
    modules_.clear();
    loadModules_();
}

void Process::loadModules_() {
    HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid_);
    if (snap == INVALID_HANDLE_VALUE) return;

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    for (BOOL ok = ::Module32FirstW(snap, &me); ok; ok = ::Module32NextW(snap, &me)) {
        ModuleInfo mi;
        mi.base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
        mi.size = static_cast<size_t>(me.modBaseSize);
        mi.end  = mi.base + mi.size;

        int len = WideCharToMultiByte(CP_UTF8, 0, me.szModule, -1,
                                       nullptr, 0, nullptr, nullptr);
        if (len > 0) {
            mi.name.resize(len - 1);
            WideCharToMultiByte(CP_UTF8, 0, me.szModule, -1,
                               &mi.name[0], len, nullptr, nullptr);
        }
        modules_.push_back(mi);
    }
    ::CloseHandle(snap);
}

const std::vector<ModuleInfo>& Process::modules() const {
    return modules_;
}

ModuleInfo Process::mainModule() const {
    return modules_.empty() ? ModuleInfo{} : modules_.front();
}

} // namespace mem
