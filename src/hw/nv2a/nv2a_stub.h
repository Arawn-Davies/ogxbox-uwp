// hw/nv2a/nv2a_stub.h
//
// SKELETON ONLY -- not built yet (see docs/ARCHITECTURE.md, "Sequencing": this comes after
// kernel HLE reaches a title's entrypoint). Pins down the module boundary for NV2A GPU
// emulation: parse pushbuffer command streams the guest writes and translate them to D3D12,
// per the LLE-leaning decision in docs/ARCHITECTURE.md section 3.
//
// This is, per docs/RISKS.md, expected to be the single largest engineering item in the
// project -- this header intentionally does not pretend otherwise by sketching a fake-simple
// interface. It marks out the real shape of the problem (command stream in, translated D3D12
// work out) and leaves the actual register-combiner/shader translation as future, scoped work.

#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace ogxbox::hw::nv2a {

// A single NV2A pushbuffer command as the guest writes it (method + argument words). Real
// values/opcodes TBD against NV2A documentation/xemu source -- this is a shape placeholder.
struct PushbufferCommand {
    std::uint32_t method = 0;
    std::vector<std::uint32_t> arguments;
};

// Parses a raw guest-memory pushbuffer region into a command stream. TODO: real
// implementation needs to track NV2A's subchannel/object-binding state machine, not just
// flat-decode a command list.
std::vector<PushbufferCommand> ParsePushbuffer(std::span<const std::uint8_t> guestMemory);

// Translates a parsed command stream into D3D12 work (fixed-function path first, per
// docs/ARCHITECTURE.md section 6). Deliberately not defined further here -- this is the
// boundary where a real design needs actual NV2A register-combiner semantics and a decision
// on offline vs. runtime shader translation (see docs/ARCHITECTURE.md section 7, open
// decisions).
struct D3D12TranslationResult; // opaque, intentionally undefined at this stage
D3D12TranslationResult TranslateToD3D12(const std::vector<PushbufferCommand>& commands);

} // namespace ogxbox::hw::nv2a
