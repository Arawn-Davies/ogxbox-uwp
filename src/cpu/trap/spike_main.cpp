// cpu/trap/spike_main.cpp
//
// Milestone 0 entry point -- see docs/FEASIBILITY_SPIKE.md for the full test plan and
// success/failure criteria. This program:
//   1. Reserves a guest memory region.
//   2. Installs the trap handler from trap.h/.cpp.
//   3. Executes a small embedded x86-64... no -- deliberately 32-bit-style privileged
//      instruction sequence written directly as machine code bytes, to trigger the trap
//      path without needing a real Xbox binary or a decoder.
//   4. Repeats the trap/resume cycle and reports whether it survives, per the spike's
//      100k-cycle success criterion.
//
// This is intentionally the ONLY thing built by CMakeLists.txt right now. Do not add
// kernel/GPU code to this target -- see docs/ARCHITECTURE.md section 6 for why the
// sequencing matters.

#include "trap.h"

#include <Windows.h>

#include <cstdio>
#include <cstring>

using namespace ogxbox::cpu;

namespace {

// A minimal machine-code blob: `in al, 0x80` (privileged I/O port read) immediately
// followed by `ret`. Encodes to E4 80 / C3. This is real x86 machine code executed
// in-process (not interpreted) -- the point of Milestone 0 is proving the *trap*, so the
// guest instruction itself is deliberately trivial rather than anything decoded from an
// actual Xbox binary.
constexpr unsigned char kPrivInstrBlob[] = {
    0xE4, 0x80,  // in al, 0x80      -> triggers EXCEPTION_PRIV_INSTRUCTION in user mode
    0xC3,        // ret
};

constexpr int kTargetCycles = 100'000;

bool ServiceTrap(TrapEvent& event) {
    auto* ctx = reinterpret_cast<CONTEXT*>(event.contextRecord);

    // We know the exact faulting instruction is 2 bytes (E4 80). A real implementation
    // needs an actual length-disassembler for arbitrary trapped instructions; hardcoding
    // the length here is intentional for Milestone 0 -- see docs/ARCHITECTURE.md, this is
    // explicitly out of scope until kernel/hw work begins.
    if (event.exceptionCode == EXCEPTION_PRIV_INSTRUCTION) {
#if defined(_M_X64)
        ctx->Rip += 2;
#else
        ctx->Eip += 2;
#endif
        return true;
    }

    return false; // anything else: not handled by this spike
}

} // namespace

int main() {
    std::printf("[spike] Milestone 0 -- trap-and-emulate feasibility check\n");

    // Guest base is arbitrary here; the real Xbox physical memory map matters once this
    // is guest-aware. For Milestone 0 we only care that a large fixed-size reservation
    // succeeds at all.
    constexpr std::uintptr_t kArbitraryGuestBase = 0x10000000;
    constexpr std::size_t kReservationSize = 64ull * 1024 * 1024; // 64MB, small on purpose

    GuestMemoryRegion region = ReserveGuestMemory(kArbitraryGuestBase, kReservationSize);
    if (!region.hostBase) {
        std::fprintf(stderr, "[spike] FAIL: could not reserve guest memory region\n");
        return 1;
    }
    std::printf("[spike] reserved %zu bytes at host address %p\n", region.sizeBytes, region.hostBase);

    // Allocate an executable page and copy the test blob into it.
    void* execPage = VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!execPage) {
        std::fprintf(stderr, "[spike] FAIL: could not allocate executable page\n");
        return 1;
    }
    std::memcpy(execPage, kPrivInstrBlob, sizeof(kPrivInstrBlob));

    DWORD oldProtect = 0;
    if (!VirtualProtect(execPage, 4096, PAGE_EXECUTE_READ, &oldProtect)) {
        std::fprintf(stderr, "[spike] FAIL: VirtualProtect to PAGE_EXECUTE_READ failed, GetLastError=%lu\n", GetLastError());
        return 1;
    }

    if (!InstallTrap(ServiceTrap)) {
        std::fprintf(stderr, "[spike] FAIL: AddVectoredExceptionHandler was refused\n");
        return 1;
    }
    std::printf("[spike] trap handler installed\n");

    using BlobFn = void(*)();
    auto* fn = reinterpret_cast<BlobFn>(execPage);

    int cycles = 0;
    for (; cycles < kTargetCycles; ++cycles) {
        fn(); // each call executes `in al, 0x80` -> traps -> ServiceTrap advances RIP -> resumes -> ret
    }

    UninstallTrap();

    std::printf("[spike] completed %d/%d trap/resume cycles\n", cycles, kTargetCycles);
    std::printf(cycles == kTargetCycles
        ? "[spike] PASS (desktop Win32) -- next: port this same test into a packaged UWP app, run in Developer Mode on real Series S hardware, and record any capability differences per docs/FEASIBILITY_SPIKE.md\n"
        : "[spike] FAIL -- did not reach target cycle count\n");

    return cycles == kTargetCycles ? 0 : 1;
}
