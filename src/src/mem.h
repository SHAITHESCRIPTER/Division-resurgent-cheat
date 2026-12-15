#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <cstdint>

namespace mem {
    extern HANDLE proc;
    extern uint32_t pid;
    extern uintptr_t base;
    extern size_t modSize;

    bool attach(const wchar_t* exe);
    void detach();

    template <class T> T read(uintptr_t a) {
        T v{};
        if (!a) return v;
        SIZE_T n = 0;
        if (!ReadProcessMemory(proc, (LPCVOID)a, &v, sizeof(T), &n) || n != sizeof(T)) return T{};
        return v;
    }
    template <class T> bool write(uintptr_t a, T v) {
        return a && WriteProcessMemory(proc, (LPVOID)a, &v, sizeof(T), nullptr);
    }
    bool readBuf(uintptr_t a, void* out, size_t len);

    uintptr_t scan(const char* pattern, const char* mask);
    uintptr_t scan(const std::string& pat);
    uintptr_t resolveRip(uintptr_t at, int dispOff, int len);
}
