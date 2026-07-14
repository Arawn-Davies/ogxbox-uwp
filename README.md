# ogxbox-uwp (working name)

Exploratory scaffold for an original Xbox emulation layer targeting Xbox Series S via a
Developer Mode UWP app. **This is a planning/spike scaffold, not a working emulator.**
Read `docs/ARCHITECTURE.md` first, then `docs/FEASIBILITY_SPIKE.md` for what to actually
build and test first, then `docs/RISKS.md`.

## Layout

```
docs/
  ARCHITECTURE.md       start here — design space, HLE/LLE split, module map
  FEASIBILITY_SPIKE.md  Milestone 0 — the only thing worth building before anything else
  RISKS.md              legal/technical/distribution risks and mitigations
src/
  cpu/trap/              privileged-instruction trap harness (Milestone 0 lives here)
  kernel/hle/             Xbox kernel thunk table skeleton (HLE)
  hw/nv2a/                NV2A GPU pushbuffer/translation skeleton (LLE-leaning)
  hw/mcpx/                MCPX southbridge stub (thin LLE)
  platform/uwp/           UWP app shell notes + Package.appxmanifest template
CMakeLists.txt           builds ONLY the Milestone 0 spike as a Win32 desktop exe
```

## What actually builds here

Only `src/cpu/trap` (the Milestone 0 spike) is meant to compile today, and only as a
**plain Win32 desktop executable** — this environment has no Windows/MSVC/UWP toolchain to
verify against, so nothing here has been compiled or run. The spike deliberately targets
Win32 (`VirtualAlloc`, `AddVectoredExceptionHandler`) rather than UWP-specific APIs first,
because that's the fastest way to iterate on the trap-and-emulate logic on a normal
Windows dev machine before touching real Series S hardware. Once the trap logic works on
desktop, `platform/uwp/` is where it gets wrapped into an actual packaged UWP app for
Developer Mode sideloading and testing against the real capability restrictions — see the
"differs on-console" note in `FEASIBILITY_SPIKE.md`.

`kernel/hle` and `hw/nv2a` are named/structured skeletons (headers + stub .cpp with `TODO`
markers) meant to pin down the module boundaries from `ARCHITECTURE.md` in code, not to be
functional yet — they're intentionally sequenced after Milestone 0 passes.

## Prerequisites for actually working on this

- Visual Studio with the UWP/GDK workload, for anything under `platform/uwp/`.
- An Xbox Series S in Developer Mode, for anything beyond the desktop spike.
- Your own dumped MCPX ROM + BIOS image (not included, not distributable — see
  `docs/RISKS.md`).
