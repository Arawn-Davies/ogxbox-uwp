// cpu/trap/trap.h
//
// Milestone 0 (see docs/FEASIBILITY_SPIKE.md): the minimum viable trap-and-emulate layer.
// Guest x86 machine code runs natively (host and original Xbox share the x86 ISA), but any
// privileged instruction or fault it triggers must be caught in user mode and emulated,
// because a Developer Mode UWP process will never be granted ring-0 execution or raw MMIO.
//
// This header defines that boundary only. It does NOT implement kernel semantics, NV2A
// register behavior, or anything guest-aware yet -- see kernel/hle and hw/nv2a for where
// that belongs once this layer is proven out.

#pragma once

#include <cstdint>
#include <functional>

namespace ogxbox::cpu {

// A reserved region of guest-addressable memory. The original Xbox maps physical RAM and
// device registers at fixed, well-known ranges that game binaries hardcode assumptions
// about; this struct tracks one such reservation inside the host process's address space.
struct GuestMemoryRegion {
    void* hostBase = nullptr;   // address returned by VirtualAlloc in the host process
    std::uintptr_t guestBase = 0; // the address guest code believes this region lives at
    std::size_t sizeBytes = 0;
};

// Reserves `sizeBytes` of host memory intended to back the guest address range starting at
// `guestBase`. Implementation TODO: on real hardware this likely needs MEM_RESERVE at a
// specific base via VirtualAlloc2 with a preferred address, plus a fallback remap/rebase
// strategy if that exact base isn't available -- test both paths in the spike, the two may
// behave differently in Developer Mode than in a desktop debug session.
GuestMemoryRegion ReserveGuestMemory(std::uintptr_t guestBase, std::size_t sizeBytes);

// Describes a single trapped event, populated by the vectored exception handler before
// handing control to a registered emulation callback.
struct TrapEvent {
    std::uint32_t exceptionCode = 0; // e.g. EXCEPTION_PRIV_INSTRUCTION, EXCEPTION_ILLEGAL_INSTRUCTION
    void* faultingAddress = nullptr;
    void* contextRecord = nullptr;   // CONTEXT* on Windows; opaque here to keep this header portable
};

// Callback invoked for each trapped event. Must emulate the effect of the faulting
// instruction and advance the instruction pointer in the context record, or return false
// to indicate the trap could not be serviced (fatal for now -- Milestone 0 does not need a
// full x86 decoder, just enough to prove the trap/resume mechanism itself works).
using TrapHandler = std::function<bool(TrapEvent&)>;

// Installs the process-wide vectored exception handler and routes trapped events to
// `handler`. Returns false if installation is refused by the platform -- this return value
// is itself part of what Milestone 0 is checking (see docs/FEASIBILITY_SPIKE.md, "Failure
// modes to explicitly capture").
bool InstallTrap(TrapHandler handler);

void UninstallTrap();

} // namespace ogxbox::cpu
