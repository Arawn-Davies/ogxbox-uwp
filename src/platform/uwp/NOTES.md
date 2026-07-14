# platform/uwp — packaging notes

Nothing here is buildable in this environment (no MSVC/UWP/GDK toolchain available). This
folder exists to record what the Milestone 0 desktop spike (`src/cpu/trap`) needs to become
once it's wrapped as an actual packaged UWP app for Developer Mode sideloading.

## What changes going from desktop Win32 to packaged UWP

- Entry point becomes an `IFrameworkView`/`CoreApplication` app (or, if targeting GDK
  specifically, the GDK's own app model) instead of a plain `main()`.
- `Package.appxmanifest` (template alongside this file) needs explicit capability
  declarations. Which capabilities are actually required for `VirtualAlloc` at scale and
  `AddVectoredExceptionHandler` to work as they do on desktop is an open question — this is
  precisely what Milestone 0's on-console run is meant to determine, not something to guess
  at in advance.
- Deployment is via Developer Mode sideloading (the same mechanism the Xenia Canary UWP
  port uses), not the Store. Don't add Store-certification-oriented manifest entries.

## Sequencing

Do not start on this folder until `src/cpu/trap`'s desktop spike (Milestone 0, part 1)
passes locally. Porting to a packaged app and running on real Series S hardware in
Developer Mode is Milestone 0, part 2 — see `docs/FEASIBILITY_SPIKE.md`.
