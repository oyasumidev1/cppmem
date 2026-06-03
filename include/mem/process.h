#pragma once
#include "types.h"

namespace mem {

class Process {
public:
    Process();
    explicit Process(DWORD pid);
    explicit Process(const char* procName);
    ~Process();

    Process(const Process&)            = delete;
    Process& operator=(const Process&) = delete;
    Process(Process&&)                 = delete;
    Process& operator=(Process&&)     = delete;

    bool attach(DWORD pid);
    bool attach(const char* procName);
    void refreshModules();

    bool   isValid() const;
    HANDLE handle()  const;
    DWORD  pid()     const;

    const std::vector<ModuleInfo>& modules() const;
    ModuleInfo mainModule() const;

private:
    void closeHandle_();
    void loadModules_();

    HANDLE               hProcess_ = nullptr;
    DWORD                pid_      = 0;
    std::vector<ModuleInfo> modules_;
};

} // namespace mem
