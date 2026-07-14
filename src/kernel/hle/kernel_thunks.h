// kernel/hle/kernel_thunks.h
//
// SKELETON ONLY -- not built by CMakeLists.txt yet (see docs/ARCHITECTURE.md, "Sequencing").
// This pins down the module boundary for the kernel HLE layer: intercept calls a guest
// Xbox binary makes into its kernel import table and service them against UWP-safe APIs
// instead of the real (ring-0, hardware-backed) original Xbox kernel.
//
// Reference for the real export surface this needs to eventually cover: the Xbox kernel
// exports (xboxkrnl.exe) as documented by the CXBX-Reloaded and nxdk projects -- threading
// (Nt*Thread, Ke* scheduler primitives), memory (Mm*), synchronization (Ke* events/mutants),
// XactEngine audio, and the XAPI filesystem layer. This header only sketches the categories;
// filling in the actual thunk table is downstream of Milestone 0 passing.

#pragma once

#include <cstdint>

namespace ogxbox::kernel {

// Placeholder for "the guest's view of a kernel object handle." Real implementation needs
// to match the Xbox kernel's handle semantics closely enough that guest code doing its own
// bookkeeping around handles doesn't get confused -- TBD whether that means opaque integers
// backed by a host-side table (likely) or something more literal.
using GuestHandle = std::uint32_t;

// One category per kernel subsystem, matching the module map in docs/ARCHITECTURE.md.
// Each of these will eventually be a table of function pointers matching the guest ABI
// (stdcall, guest-visible struct layouts) rather than a normal C++ interface -- this is a
// planning-stage placeholder, not the real calling-convention-correct shape.
struct ThreadingThunks {
    // TODO: CreateThread, ExitThread, KeDelayExecutionThread, thread priority mapping onto
    // whatever UWP thread-priority APIs actually allow (see docs/ARCHITECTURE.md, UWP
    // constraints -- this is one of the "restricted Win32 surface" deltas to audit first).
};

struct MemoryThunks {
    // TODO: MmAllocateContiguousMemory and friends. Needs to compose with cpu::ReserveGuestMemory
    // (see cpu/trap/trap.h) rather than duplicating its own allocation logic.
};

struct AudioThunks {
    // TODO: XactEngine surface -> UWP audio graph (WASAPI via UWP-safe wrappers).
};

struct FilesystemThunks {
    // TODO: Xbox filesystem calls -> UWP StorageFolder-safe paths. Original Xbox titles
    // assume drive-letter-style paths (D:\, ISO mount points); this needs a translation
    // layer, not a passthrough.
};

struct KernelThunkTable {
    ThreadingThunks threading;
    MemoryThunks memory;
    AudioThunks audio;
    FilesystemThunks filesystem;
};

} // namespace ogxbox::kernel
