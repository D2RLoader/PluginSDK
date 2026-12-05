#pragma once

#include <cstdint>

namespace D2RL {

struct PluginContext;

/// Selects the instruction that a plugin asks patchRel32 to write.
/// @origin d2rloader
/// @since 0.2.0
enum class Rel32PatchKind : uint32_t {
	/// Writes a near jump to the target with a signed 32-bit relative displacement.
	Jump = 1,
	/// Writes a near call to the target with a signed 32-bit relative displacement.
	Call = 2,
};

using PatchBytesFn         = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, const void* bytes, uint32_t size) noexcept;
using PatchFillFn          = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t value, uint32_t size) noexcept;
using PatchWriteFn         = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t value, uint32_t size) noexcept;
// The source and target RVAs must both be inside the loaded D2R.exe image.
using PatchRel32Fn         = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size, Rel32PatchKind kind) noexcept;
using CheckExpectedBytesFn = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize) noexcept;

}
