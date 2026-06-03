#include <mem/mem.h>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <iomanip>
#include <windows.h>

using namespace mem;

void printHex(const void* data, size_t size, uintptr_t base = 0) {
    const unsigned char* p = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < size; ++i) {
        std::cout << std::hex << std::setfill('0') << std::setw(2)
                  << static_cast<int>(p[i]) << " ";
        if ((i + 1) % 16 == 0) {
            std::cout << "  |  ";
            for (size_t j = i - 15; j <= i; ++j)
                std::cout << (isprint(p[j]) ? static_cast<char>(p[j]) : '.');
            std::cout << "\n" << std::hex << std::setfill('0')
                      << std::setw(8) << (base + i + 1) << "  ";
        }
    }
    size_t rem = size % 16;
    if (rem != 0) {
        for (size_t i = 0; i < 16 - rem; ++i) std::cout << "   ";
        std::cout << "  |  ";
        for (size_t i = size - rem; i < size; ++i)
            std::cout << (isprint(p[i]) ? static_cast<char>(p[i]) : '.');
    }
    std::cout << "\n";
}

void demoRead(Process& proc) {
    std::cout << "\n[Read Memory]\n";
    if (!proc.isValid()) { std::cout << "No process attached.\n"; return; }

    std::cout << "Modules:\n";
    for (const auto& m : proc.modules()) {
        std::cout << "  " << std::hex << std::setfill('0')
                  << "0x" << std::setw(8) << m.base << "  "
                  << std::setfill(' ') << std::setw(32) << m.name
                  << "  size=0x" << m.size << "\n";
    }

    auto mod = proc.mainModule();
    if (mod.base != 0) {
        std::cout << "\nFirst 256 bytes of " << mod.name << ":\n";
        std::cout << std::hex << std::setfill('0') << std::setw(8) << mod.base << "  ";
        bytes data = readBytes(proc, mod.base, 256);
        if (!data.empty()) {
            printHex(data.data(), data.size(), mod.base);
        }
    }
}

void demoRegions(Process& proc) {
    std::cout << "\n[Memory Regions]\n";
    if (!proc.isValid()) { std::cout << "No process attached.\n"; return; }

    auto regions = getRegions(proc);
    std::cout << "Total: " << std::dec << regions.size() << " regions\n";

    int shown = 0;
    for (const auto& r : regions) {
        if (!r.readable) continue;
        std::cout << std::hex << std::setfill('0')
                  << "0x" << std::setw(8) << r.baseAddress
                  << "  size: 0x" << std::setw(8) << r.regionSize
                  << "  "
                  << (r.writable   ? "RW" : "R-")
                  << (r.executable ? "X"  : " ")
                  << "  "
                  << (r.type == MEM_IMAGE   ? "IMAGE"   :
                     r.type == MEM_MAPPED  ? "MAPPED"  :
                     r.type == MEM_PRIVATE? "PRIVATE" : "???")
                  << "\n";
        if (++shown >= 20) {
            std::cout << "... (" << regions.size() << " total)\n";
            break;
        }
    }
}

void demoScan(Process& proc) {
    std::cout << "\n[AOB Scan]\n";
    if (!proc.isValid()) { std::cout << "No process attached.\n"; return; }

    auto mod = proc.mainModule();
    if (mod.base == 0) return;

    std::cout << "Scanning " << mod.name << " for \"MZ\"...\n";
    auto results = aobScan(proc, mod.base, mod.end, "MZ");
    std::cout << "Found " << std::dec << results.size() << " match(es)\n";
    for (const auto& r : results) {
        std::cout << "  0x" << std::hex << std::setfill('0')
                  << std::setw(8) << r.address << "\n";
    }
}

void runREPL(Process& proc) {
    std::cout << "\n========== Interactive REPL ==========\n";
    std::cout << "  r <addr> [size]      - read memory (default 16 bytes)\n";
    std::cout << "  w <addr> <hex...>    - write bytes (e.g. w 0x401000 90 90 90)\n";
    std::cout << "  s <pattern>           - AOB scan (e.g. s \"48 8B 05 ?? ?? ?? ??\")\n";
    std::cout << "  p <base> <off...>    - follow pointer chain\n";
    std::cout << "  str <addr> [len]     - read string (default 64)\n";
    std::cout << "  regs                 - list memory regions\n";
    std::cout << "  q                    - quit\n";
    std::cout << "> ";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) { std::cout << "> "; continue; }

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "q" || cmd == "quit") break;

        else if (cmd == "r") {
            uintptr_t addr; int size = 16;
            iss >> std::hex >> addr >> std::dec >> size;
            bytes data = readBytes(proc, addr, size);
            if (!data.empty()) {
                std::cout << std::hex << std::setfill('0') << std::setw(8) << addr << "  ";
                printHex(data.data(), data.size(), addr);
            } else {
                std::cout << "[!] Read failed.\n";
            }
        }

        else if (cmd == "w") {
            uintptr_t addr;
            std::string hexStr;
            iss >> std::hex >> addr;
            std::getline(iss, hexStr);
            std::istringstream hexStream(hexStr);
            bytes data;
            unsigned int b;
            while (hexStream >> std::hex >> b) data.push_back(static_cast<unsigned char>(b));
            if (!data.empty()) {
                bytes saved = patch(proc, addr, data);
                if (!saved.empty())
                    std::cout << "Patched " << data.size() << " bytes at 0x" << std::hex << addr << "\n";
                else
                    std::cout << "[!] Write failed.\n";
            }
        }

        else if (cmd == "s") {
            std::string pattern;
            iss >> std::quoted(pattern);
            if (!proc.isValid()) { std::cout << "[!] No process.\n"; }
            else {
                auto results = aobScan(proc, proc.modules().front().base,
                                       proc.modules().front().end, pattern.c_str());
                std::cout << "Found " << std::dec << results.size() << " match(es)\n";
                for (const auto& r : results)
                    std::cout << "  0x" << std::hex << std::setfill('0') << std::setw(8) << r.address << "\n";
            }
        }

        else if (cmd == "p") {
            uintptr_t base;
            std::vector<int> offsets;
            iss >> std::hex >> base;
            int off;
            while (iss >> std::hex >> off) offsets.push_back(off);
            uintptr_t result = followPtr(proc, base, offsets);
            std::cout << "Result: 0x" << std::hex << std::setfill('0') << std::setw(8) << result << "\n";
        }

        else if (cmd == "str") {
            uintptr_t addr; int len = 64;
            iss >> std::hex >> addr >> std::dec >> len;
            std::cout << "\"" << readString(proc, addr, len) << "\"\n";
        }

        else if (cmd == "regs") {
            demoRegions(proc);
        }

        else if (cmd == "nop") {
            uintptr_t addr; size_t len = 1;
            iss >> std::hex >> addr >> std::dec >> len;
            bytes saved = nop(proc, addr, len);
            if (!saved.empty())
                std::cout << "NOP'd " << len << " bytes at 0x" << std::hex << addr << "\n";
            else
                std::cout << "[!] NOP failed.\n";
        }

        else if (cmd == "sym") {
            std::string sub;
            iss >> sub >> std::ws;
            if (sub == "get") {
                std::string name;
                iss >> name;
                uintptr_t addr = getSymbol(name.c_str());
                std::cout << name << " = 0x" << std::hex << addr << "\n";
            } else if (sub == "set") {
                std::string name;
                uintptr_t addr;
                iss >> name >> std::hex >> addr;
                registerSymbol(name.c_str(), addr);
                std::cout << "Registered " << name << " = 0x" << addr << "\n";
            } else {
                std::cout << "sym get <name> | sym set <name> <addr>\n";
            }
        }

        else if (cmd == "alloc") {
            size_t sz = 4096;
            iss >> std::dec >> sz;
            AllocBlock blk = alloc(proc, sz, "REPL", true);
            if (blk.address)
                std::cout << "Allocated at 0x" << std::hex << blk.address
                          << " size=0x" << sz << "\n";
            else
                std::cout << "[!] alloc failed.\n";
        }

        else if (cmd == "help") {
            std::cout << "Commands: r, w, s, p, str, regs, nop, sym, alloc, q\n";
        }

        else {
            std::cout << "Unknown: " << cmd << ". Type 'help'.\n";
        }
        std::cout << "> ";
    }
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::cout << "=== cppmem - C++ Memory Debugger ===\n";

    Process proc;

    if (argc > 1) {
        if (!proc.attach(argv[1])) {
            std::cerr << "[!] Failed to attach to: " << argv[1] << "\n";
            return 1;
        }
        std::cout << "[+] Attached to PID " << std::dec << proc.pid() << "\n";
    } else {
        std::cout << "[*] No target. Running self-test...\n";
        proc.attach(::GetCurrentProcessId());
        std::cout << "[+] Self PID: " << std::dec << proc.pid() << "\n";

        demoRead(proc);
        demoRegions(proc);
        demoScan(proc);
    }

    runREPL(proc);
    std::cout << "\nDone.\n";
    return 0;
}
