#include "mem.h"
#include <psapi.h>
#include <tlhelp32.h>
#include <sstream>

namespace mem {
    HANDLE proc = nullptr; uint32_t pid = 0; uintptr_t base = 0; size_t modSize = 0;

    bool attach(const wchar_t* exe) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;
        PROCESSENTRY32W pe{ sizeof(pe) };
        bool found = false;
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe))
            if (!_wcsicmp(pe.szExeFile, exe)) { pid = pe.th32ProcessID; found = true; break; }
        CloseHandle(snap);
        if (!found) return false;

        proc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
        if (!proc) return false;

        HMODULE mods[1024]; DWORD need = 0;
        if (!EnumProcessModulesEx(proc, mods, sizeof(mods), &need, LIST_MODULES_64_BIT)) return false;
        base = (uintptr_t)mods[0];
        MODULEINFO mi{};
        if (!GetModuleInformation(proc, (HMODULE)base, &mi, sizeof(mi))) return false;
        modSize = mi.SizeOfImage;
        return true;
    }

    void detach() { if (proc) CloseHandle(proc); proc = nullptr; pid = 0; base = 0; modSize = 0; }

    bool readBuf(uintptr_t a, void* out, size_t len) {
        if (!a || !len) return false;
        SIZE_T n = 0;
        return ReadProcessMemory(proc, (LPCVOID)a, out, len, &n) && n == len;
    }

    uintptr_t scan(const char* pattern, const char* mask) {
        if (!base || !modSize) return 0;
        std::vector<uint8_t> buf(modSize);
        if (!readBuf(base, buf.data(), modSize)) return 0;
        size_t mlen = strlen(mask);
        for (size_t i = 0; i + mlen < modSize; ++i) {
            bool ok = true;
            for (size_t j = 0; j < mlen; ++j)
                if (mask[j] == 'x' && buf[i + j] != (uint8_t)pattern[j]) { ok = false; break; }
            if (ok) return base + i;
        }
        return 0;
    }

    uintptr_t scan(const std::string& pat) {
        std::istringstream ss(pat);
        std::string tok, bytes, mask;
        while (ss >> tok) {
            if (tok == "?" || tok == "??") { bytes += '\0'; mask += '?'; }
            else { bytes += (char)std::stoul(tok, nullptr, 16); mask += 'x'; }
        }
        return bytes.empty() ? 0 : scan(bytes.c_str(), mask.c_str());
    }

    uintptr_t resolveRip(uintptr_t at, int dispOff, int len) {
        int32_t rel = read<int32_t>(at + dispOff);
        return at + len + rel;
    }
}
