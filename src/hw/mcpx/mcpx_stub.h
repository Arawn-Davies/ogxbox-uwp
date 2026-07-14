// hw/mcpx/mcpx_stub.h
//
// SKELETON ONLY -- not built yet. Per docs/ARCHITECTURE.md section 5, MCPX emulation here
// is explicitly scoped THIN: only as far as boot and audio require, not a goal to fully
// emulate the southbridge. This header exists mainly to keep the module boundary visible
// in the tree rather than to define real behavior yet.

#pragma once

namespace ogxbox::hw::mcpx {

// TODO, scoped narrowly per docs/ARCHITECTURE.md:
//  - Boot-time SMBus transactions the kernel expects to see during early init.
//  - Whatever legacy IO the kernel HLE layer (kernel/hle) can't avoid touching directly.
// Explicitly NOT a goal: general southbridge device fidelity. If kernel HLE can avoid
// needing a piece of MCPX behavior at all, prefer that over emulating it here.

} // namespace ogxbox::hw::mcpx
