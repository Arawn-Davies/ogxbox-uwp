// cpu/trap/trap.cpp
//
// Reference Win32 implementation of the trap boundary declared in trap.h. Deliberately
// targets plain desktop Win32 first (see README.md) so the trap/resume mechanism can be
// iterated on without a UWP/GDK toolchain or console hardware. Porting this to actually
// run inside a packaged UWP process is the next step once the desktop version is proven,
// and is expected to surface capability differences -- do not assume this file works
// unmodified under UWP; see docs/FEASIBILITY_SPIKE.md.

#include "trap.h"

#include <Windows.h>

#include <atomic>
#include <cstdio>

namespace ogxbox::cpu {

namespace {
    TrapHandler g_handler;
    PVOID g_vehHandle = nullptr;
    std::atomic<std::uint64_t> g_trapCount{0};

    LONG CALLBACK VectoredHandler(EXCEPTION_POINTERS* info) {
        const DWORD code = info->ExceptionRecord->ExceptionCode;

        // Only intercept the exception classes Milestone 0 cares about; let everything
        // else (access violations from real bugs, etc.) propagate normally so this
        // doesn't mask unrelated crashes during development.
        if (code != EXCEPTION_PRIV_INSTRUCTION && code != EXCEPTION_ILLEGAL_INSTRUCTION) {
            return EXCEPTION_CONTINUE_SEARCH;
        }

        if (!g_handler) {
            return EXCEPTION_CONTINUE_SEARCH;
        }

        TrapEvent event;
        event.exceptionCode = code;
        event.faultingAddress = info->ExceptionRecord->ExceptionAddress;
        event.contextRecord = info->ContextRecord;

        g_trapCount.fetch_add(1, std::memory_order_relaxed);

        if (g_handler(event)) {
            return EXCEPTION_CONTINUE_EXECUTION;
        }

        std::fprintf(stderr,
            "[trap] unhandled trap (code=0x%08lX) at %p -- handler declined to service it\n",
            code, event.faultingAddress);
        return EXCEPTION_CONTINUE_SEARCH;
    }
} // namespace

GuestMemoryRegion ReserveGuestMemory(std::uintptr_t guestBase, std::size_t sizeBytes) {
    GuestMemoryRegion region;
    region.guestBase = guestBase;
    region.sizeBytes = sizeBytes;

    // TODO: try VirtualAlloc2 with MEM_RESERVE and a preferred address matching
    // guestBase first (closest to what a fixed-address guest memory map needs); fall back
    // to an OS-chosen address + host-side rebasing if that's refused. On UWP the
    // preferred-address path may simply not be granted -- capture that explicitly rather
    // than silently falling back, per docs/FEASIBILITY_SPIKE.md.
    region.hostBase = VirtualAlloc(nullptr, sizeBytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    if (!region.hostBase) {
        std::fprintf(stderr, "[trap] VirtualAlloc failed, GetLastError=%lu\n", GetLastError());
    }

    return region;
}

bool InstallTrap(TrapHandler handler) {
    g_handler = std::move(handler);

    // First (highest-priority) handler in the chain. TODO: confirm AddVectoredExceptionHandler
    // is actually permitted to install and fire inside a packaged UWP process in Developer
    // Mode -- this is one of the two or three things Milestone 0 exists to answer.
    g_vehHandle = AddVectoredExceptionHandler(1, VectoredHandler);
    return g_vehHandle != nullptr;
}

void UninstallTrap() {
    if (g_vehHandle) {
        RemoveVectoredExceptionHandler(g_vehHandle);
        g_vehHandle = nullptr;
    }
    g_handler = nullptr;
}

} // namespace ogxbox::cpu
