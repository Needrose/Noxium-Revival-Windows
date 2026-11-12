#include "dm.hpp"
#include <cstring>
#include <iostream>
#include <libproc.h>
#include <mach/mach_vm.h>
#include <mach/vm_region.h>
#include <mach-o/dyld_images.h>
#include <mach-o/loader.h>
#include <limits>
#include <unistd.h>

namespace memory {

static task_t task = MACH_PORT_NULL;
static pid_t pid = 0;
static uptr imageBase = 0;
static cpu_type_t cpu = 0;

static uptr scanImage(task_t t, cpu_type_t& cpu);

void setTask(task_t t) {
    task = t;
    imageBase = 0;
    cpu = 0;
}

task_t machTask() {
    return task;
}

pid_t machPid() {
    return pid;
}

bool valid(uptr addr) {
    if (addr <= 0x400000)
        return false;
    if (addr >= 0x7FFFFFFFFFFFFFFF)
        return false;
    if (addr == 0xCCCCCCCCCCCCCCCC)
        return false;

    return true;
}

bool read(uptr addr, void* out, size_t size) {
    if (!valid(addr) || !out || task == MACH_PORT_NULL)
        return false;

    mach_vm_size_t got = 0;
    kern_return_t kr = mach_vm_read_overwrite(
        task,
        addr,
        size,
        reinterpret_cast<mach_vm_address_t>(out),
        &got
    );

    return kr == KERN_SUCCESS && got == size;
}

bool write(uptr addr, const void* in, size_t size) {
    if (!valid(addr) || !in || task == MACH_PORT_NULL || size > std::numeric_limits<mach_msg_type_number_t>::max())
        return false;

    kern_return_t kr = mach_vm_write(
        task,
        addr,
        reinterpret_cast<vm_offset_t>(in),
        static_cast<mach_msg_type_number_t>(size)
    );

    return kr == KERN_SUCCESS;
}

static bool isX86() {
    if (!cpu)
        base();
    return cpu == CPU_TYPE_X86_64;
}

std::string readString(uptr addr, size_t limit) {
    if (!valid(addr))
        return {};

    uptr data = addr;
    int64_t len = 0;

    if (isX86()) {
        uint8_t b = read<uint8_t>(addr);
        if (b & 1) {
            len = read<int64_t>(addr + 8);
            data = read<uptr>(addr + 16);
        } else {
            len = b >> 1;
            data = addr + 1;
        }
    } else {
        uint8_t flag = read<uint8_t>(addr + Offsets::Misc::StringFlag);
        len = flag;
        if (flag & 0x80) {
            data = read<uptr>(addr);
            len = read<int64_t>(addr + Offsets::Misc::StringLength);
        }
    }

    if (len <= 0 || static_cast<uint64_t>(len) > limit)
        return {};
    if (data != addr && !valid(data))
        return {};

    std::string out(static_cast<size_t>(len), '\0');
    if (!read(data, out.data(), static_cast<size_t>(len)))
        return {};

    return out;
}

bool attach() {
#if defined(NOX_X86) || defined(__x86_64__)
    const cpu_type_t wanted = CPU_TYPE_X86_64;
#else
    const cpu_type_t wanted = CPU_TYPE_ARM64;
#endif
    pid_t pids[4096]{};
    int bytes = proc_listpids(PROC_ALL_PIDS, 0, pids, sizeof(pids));
    if (bytes <= 0)
        return false;
    int n = bytes / sizeof(pid_t);

    for (int i = 0; i < n; i++) {
        char name[256] = {0};
        proc_name(pids[i], name, sizeof(name));
        if (strcmp(name, "RobloxPlayer") != 0)
            continue;

        task_t t;
        kern_return_t kr = task_for_pid(mach_task_self(), pids[i], &t);
        if (kr != KERN_SUCCESS) {
            std::cerr << "couldnt attach to pid " << pids[i] << ": " << mach_error_string(kr) << '\n'; // if ur getting this then u most likely didn't codesign roblox.app
            continue;
        }

        cpu_type_t type = 0;
        uptr image = scanImage(t, type);

        if (image && type == wanted) {
            setTask(t);
            pid = pids[i];
            imageBase = image;
            cpu = type;
            return true;
        }

        mach_port_deallocate(mach_task_self(), t);
    }

    return false;
}

bool select(int argc, char** argv) {
    pid_t pids[4096]{};
    auto bytes = proc_listpids(PROC_ALL_PIDS, 0, pids, sizeof(pids));
    if (bytes <= 0)
        return true;

    for (int i = 0; i < bytes / static_cast<int>(sizeof(pid_t)); ++i) {
        char name[256]{};
        if (proc_name(pids[i], name, sizeof(name)) <= 0 || strcmp(name, "RobloxPlayer") != 0)
            continue;

        task_t t = MACH_PORT_NULL;
        if (task_for_pid(mach_task_self(), pids[i], &t) != KERN_SUCCESS)
            continue;
        cpu_type_t type = 0;
        auto image = scanImage(t, type);
        mach_port_deallocate(mach_task_self(), t);
        if (!image || (type != CPU_TYPE_ARM64 && type != CPU_TYPE_X86_64))
            continue;

#if defined(__x86_64__)
        constexpr cpu_type_t current = CPU_TYPE_X86_64;
#else
        constexpr cpu_type_t current = CPU_TYPE_ARM64;
#endif
        if (type == current)
            return true;

        char path[PROC_PIDPATHINFO_MAXSIZE]{};
        if (proc_pidpath(getpid(), path, sizeof(path)) <= 0)
            return false;

        std::vector<char*> args;
        args.push_back(const_cast<char*>("arch"));
        args.push_back(const_cast<char*>(type == CPU_TYPE_X86_64 ? "-x86_64" : "-arm64"));
        args.push_back(path);
        for (int j = 1; j < argc; ++j)
            args.push_back(argv[j]);
        args.push_back(nullptr);
        execv("/usr/bin/arch", args.data());
        return false;
    }
    return true;
}

uptr allocate(size_t size) {
    if (task == MACH_PORT_NULL || size == 0)
        return 0;

    mach_vm_address_t addr = 0;
    if (mach_vm_allocate(task, &addr, size, VM_FLAGS_ANYWHERE) != KERN_SUCCESS)
        return 0;

    return static_cast<uptr>(addr);
}

bool deallocate(uptr addr, size_t size) {
    if (task == MACH_PORT_NULL || !addr || size == 0)
        return false;

    return mach_vm_deallocate(task, addr, size) == KERN_SUCCESS;
}

// all this does is it gets the base address of RobloxPlayer along with the cpu type for base() to use
static uptr scanImage(task_t t, cpu_type_t& cpu) {
    cpu = 0;
    if (t == MACH_PORT_NULL)
        return 0;

    mach_vm_address_t addr = 0;

    for (int guard = 0; guard < 200000; ++guard) {
        mach_vm_size_t size = 0;
        vm_region_basic_info_data_64_t info{};
        mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
        mach_port_t object = MACH_PORT_NULL;

        kern_return_t kr = mach_vm_region(
            t, &addr, &size, VM_REGION_BASIC_INFO_64,
            reinterpret_cast<vm_region_info_t>(&info), &count, &object);

        if (object != MACH_PORT_NULL)
            mach_port_deallocate(mach_task_self(), object);

        if (kr != KERN_SUCCESS || size == 0)
            break;

        if (info.protection & VM_PROT_READ) {
            mach_header_64 header{};
            mach_vm_size_t got = 0;
            kern_return_t r = mach_vm_read_overwrite(
                t, addr, sizeof(header),
                reinterpret_cast<mach_vm_address_t>(&header), &got);
            if (r == KERN_SUCCESS && got == sizeof(header) &&
                header.magic == MH_MAGIC_64 && header.filetype == MH_EXECUTE) {
                cpu = header.cputype;
                return addr;
            }
        }

        if (size > std::numeric_limits<mach_vm_address_t>::max() - addr)
            break;
        addr += size;
    }

    return 0;
}

// this gets the base address of RobloxPlayer with the help of the above function ofc
uptr base() {
    if (task == MACH_PORT_NULL)
        return 0;
    if (imageBase)
        return imageBase;

    imageBase = scanImage(task, cpu);
    return imageBase;
}

}
