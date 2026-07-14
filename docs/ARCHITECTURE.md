# OG Xbox on Xbox Series S (UWP / Developer Mode) — Architecture Notes

Status: exploratory / pre-spike. This document frames the design space; it does not commit
to a final architecture. Target runtime is a Developer Mode UWP app on Xbox Series S
(GDK/UWP app model), not a retail Store release — see `RISKS.md` for why.

## 1. Goal

Run original Xbox (2001, NV2A/Coppermine-based) titles on Xbox Series S hardware via a
Developer Mode sideloaded UWP app, using Series S's own CPU/GPU to do the emulation work
(no cloud streaming).

## 2. Prior art this plan leans on

- **xemu** (LLE): emulates MCPX, NV2A, APU, and the original x86 kernel faithfully.
  Desktop-only today; GL-based renderer. Reference for hardware behavior and for which
  quirks actually matter to game compatibility.
- **CXBX-Reloaded** (HLE): intercepts Xbox kernel thunks, redirects to Win32/D3D9.
  Reference for the kernel API surface and the scope of the per-title fixup problem.
- **Xenia Canary UWP port**: proof that a UWP app on Xbox Series consoles, in Developer
  Mode, can host a JIT-based emulator with a custom GPU command-buffer translator and get
  acceptable performance. This is the closest existing precedent for "can the sandbox even
  do this," and the plan below borrows its packaging/capability approach rather than
  re-deriving it from scratch.

## 3. Why "hybrid, decided per subsystem" instead of picking HLE or LLE up front

The two strategies fail differently, and the failure modes map cleanly onto different
subsystems:

- Kernel API surface (threads, memory objects, XactEngine, filesystem): HLE is cheap here
  because these are semantically well-documented Win32-shaped calls. LLE would mean
  emulating a real Pentium III-era kernel scheduler for no compatibility benefit.
- GPU (NV2A): HLE ("reimplement D3D8/D3D9 calls against D3D12") is what CXBX-Reloaded does
  and it works, but the NV2A exposes a lower-level fixed-function/combiner pipeline than
  D3D8's own abstraction, so titles that push vendor-specific NV2A behavior directly
  (common in first-party and late-generation titles) break under pure HLE. LLE (translate
  NV2A pushbuffers/shaders, xemu-style) is more accurate but is the single largest
  engineering item in the whole project.
- Privileged/ring-0 instructions and MMU/segmentation setup: neither purely HLE nor purely
  LLE — this needs a thin trap layer regardless of strategy, because UWP will never grant
  ring-0 execution. See Module Map, `cpu/trap`.

Recommendation carried into the scaffold: **HLE kernel, LLE-leaning GPU, mandatory trap
layer underneath both.** This mirrors where CXBX-Reloaded and xemu each independently ended
up being strong, and defers the GPU HLE/LLE call per-title if pure LLE proves too slow on
Series S hardware.

## 4. UWP / Developer Mode constraints that shape every subsystem

- **No ring-0, no raw MMIO.** Guest code assumes direct hardware register access. Every
  such access must be trapped and serviced in user mode. This is true even though host and
  guest share an x86 ISA — matching ISA saves you a CPU recompiler, not this.
- **No runtime code generation in retail-certified contexts.** Doesn't block Developer Mode
  sideloading, but does mean the project can never ship as a Store-certified retail app if
  it needs a JIT anywhere (GPU shader translation likely does).
- **Restricted Win32 surface.** HLE kernel thunks that call arbitrary Win32 APIs (as
  CXBX-Reloaded does) need to be re-audited against what's actually available under
  UWP/GDK — file I/O, thread priority APIs, and D3D9-vs-D3D12 are the three biggest deltas.
- **D3D12-only graphics.** No user-mode OpenGL/Vulkan on the console. xemu's existing GL
  renderer is not portable as-is; the GPU backend is a from-scratch D3D12 target regardless
  of HLE/LLE choice.
- **Package capability constraints.** Developer Mode relaxes some restrictions but the app
  still runs as a packaged UWP app with a `Package.appxmanifest` capability declaration —
  memory-mapping large fixed guest address ranges and installing exception handlers both
  need to be validated as actually permitted before any other work is worth doing. This is
  exactly what Milestone 0 (`FEASIBILITY_SPIKE.md`) tests.
- **MCPX/BIOS dependency.** Legal/technical bootstrap requirement independent of platform —
  the emulator cannot boot without a user-supplied MCPX ROM + BIOS dump, same as xemu.

## 5. Module map (see repo scaffold under `src/`)

| Module | Strategy | Notes |
|---|---|---|
| `cpu/trap` | mandatory, both strategies | Vectored-exception-based trap for privileged instrs (`IN`/`OUT`, `CR`/`MSR` access, `LGDT`/`LIDT`), guest memory map setup. This is Milestone 0. |
| `kernel/hle` | HLE | Thunk table for `Xapi`/kernel exports: threading, memory (`MmAllocateContiguousMemory` etc.), XactEngine audio, filesystem shim onto UWP `StorageFolder`-safe paths. |
| `hw/nv2a` | LLE-leaning | Pushbuffer parser + command translator targeting D3D12; register-combiner and vertex-shader-to-DXBC/DXIL translation is the largest single item in the project. |
| `hw/mcpx` | LLE (thin) | SMBus/APU/legacy IO stubs only as far as boot and audio require; not a goal to fully emulate the southbridge. |
| `platform/uwp` | — | App entry point, `Package.appxmanifest`, capability declarations, Developer Mode packaging notes. |

## 6. Sequencing

1. **Milestone 0 — Feasibility spike** (see `FEASIBILITY_SPIKE.md`): prove the trap layer
   and guest memory model work at all inside a Developer Mode UWP app on real Series S
   hardware. Everything else is gated on this.
2. Kernel HLE thunk table, enough to reach a title's entrypoint without touching the GPU
   (expect a black screen / hang at first draw call — that's the expected stopping point).
3. NV2A pushbuffer capture + D3D12 translation, starting with fixed-function paths before
   vertex/pixel shader translation.
4. Audio (XactEngine → UWP audio graph), input (duke/S controller mapping — likely trivial,
   Series S already has standard controller APIs), storage (ISO/XISO image mounting).
5. Compatibility pass across a small fixed title set before widening scope.

## 7. Open decisions (not resolved by this doc)

- Whether GPU shader translation is done ahead-of-time (offline, per-title asset pipeline)
  or at runtime (JIT) — runtime is more general but collides harder with codegen
  restrictions even in Developer Mode's more permissive posture.
- How much of xemu's existing NV2A translation logic can be ported vs. needs a rewrite
  targeting D3D12 instead of GL.
- Whether kernel HLE or a thin LLE kernel (run the real Xbox kernel binary under the trap
  layer) is less total effort — CXBX-Reloaded's growing per-title fixup list is the
  cautionary example for pure HLE.
