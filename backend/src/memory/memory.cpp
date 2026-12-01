#include <iostream>
#include <cstring>
#include <windows.h>
#include <tlhelp32.h>
#include "dm.hpp"

extern "C" {
    LONG Luck_ReadVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T NumberOfBytesToRead, PSIZE_T NumberOfBytesRead);
    LONG Luck_WriteVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T NumberOfBytesToWrite, PSIZE_T NumberOfBytesWritten);
}

namespace memory {

static HANDLE process = nullptr;
static DWORD pid = 0;
static thread_local Target* current = nullptr;

void use(Target* target) {
    current = target;
}

void setProcess(HANDLE proc) {
    if (process && process != INVALID_HANDLE_VALUE)
        CloseHandle(process);
    process = proc;
    pid = proc ? GetProcessId(proc) : 0;
}

HANDLE processHandle() {
    return current ? current->process : process;
}

DWORD processId() {
    return current ? current->pid : pid;
}

bool isX86() {
    return true;
}

bool valid(uptr addr) {
    return addr > 0x400000 && addr < 0x7FFFFFFFFFFFFFFF &&
           addr != 0xCCCCCCCCCCCCCCCC;
}

bool read(HANDLE target, uptr addr, void* out, size_t size) {
    if (!valid(addr) || !out || !target)
        return false;
    SIZE_T got = 0;
    LONG status = Luck_ReadVirtualMemory(target, reinterpret_cast<PVOID>(addr), out, size, &got);
    return status >= 0 && got == size;
}

bool read(uptr addr, void* out, size_t size) {
    return read(processHandle(), addr, out, size);
}

bool write(uptr addr, const void* in, size_t size) {
    HANDLE target = processHandle();
    if (!valid(addr) || !in || !target)
        return false;
    SIZE_T written = 0;
    LONG status = Luck_WriteVirtualMemory(target, reinterpret_cast<PVOID>(addr), const_cast<void*>(in), size, &written);
    return status >= 0 && written == size;
}

std::string readString(uptr addr, size_t limit) {
    if (!valid(addr) || !processHandle())
        return {};

    std::int32_t len = read<std::int32_t>(addr + 0x10);
    if (len <= 0 || static_cast<size_t>(len) > limit)
        return {};

    uptr data = (len >= 16) ? read<uptr>(addr) : addr;
    if (data != addr && !valid(data))
        return {};

    std::string out(static_cast<size_t>(len), '\0');
    if (!read(data, out.data(), static_cast<size_t>(len)))
        return {};

    return out;
}

static uptr moduleBase(DWORD targetPid) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, targetPid);
    if (snapshot == INVALID_HANDLE_VALUE)
        return 0;

    MODULEENTRY32W mod{};
    mod.dwSize = sizeof(MODULEENTRY32W);

    uptr baseAddr = 0;
    if (Module32FirstW(snapshot, &mod))
        baseAddr = reinterpret_cast<uptr>(mod.modBaseAddr);

    CloseHandle(snapshot);
    return baseAddr;
}

bool inspect(DWORD targetPid, HANDLE& target, uptr& image) {
    HANDLE proc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, targetPid);
    if (!proc)
        return false;

    uptr baseAddr = moduleBase(targetPid);
    if (!baseAddr) {
        CloseHandle(proc);
        return false;
    }

    target = proc;
    image = baseAddr;
    return true;
}

// this looks for the first process titled "RobloxPlayerBeta.exe"
bool attach() {
    static constexpr const wchar_t* BINARY_NAME = L"RobloxPlayerBeta.exe";

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;

    DWORD targetPid = 0;
    PROCESSENTRY32W process_entry{};
    process_entry.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(snapshot, &process_entry)) {
        do {
            if (_wcsicmp(BINARY_NAME, process_entry.szExeFile) == 0) {
                targetPid = process_entry.th32ProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &process_entry));
    }

    CloseHandle(snapshot);

    if (!targetPid)
        return false;

    HANDLE proc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, targetPid);
    if (!proc) {
        std::cerr << "couldnt attach: " << GetLastError() << '\n';
        return false;
    }

    setProcess(proc);
    return true;
}

uptr base() {
    if (current && current->image)
        return current->image;

    HANDLE target = processHandle();
    if (!target)
        return 0;

    return moduleBase(GetProcessId(target));
}

uptr allocate(size_t size) {
    HANDLE target = processHandle();
    if (!target || !size)
        return 0;

    return reinterpret_cast<uptr>(VirtualAllocEx(target, nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
}

bool deallocate(uptr addr, size_t size) {
    HANDLE target = processHandle();
    if (!target || !addr)
        return false;

    (void)size;
    return VirtualFreeEx(target, reinterpret_cast<LPVOID>(addr), 0, MEM_RELEASE) != 0;
}

}
