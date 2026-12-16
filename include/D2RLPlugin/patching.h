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

/// Tells which code runs for a function of D2R.exe, and what a plugin can do at its old address.
///
/// DiagnosticsService.getFunctionInfo gives the kind of a function. A function wrap of MutationService works for
/// each kind.
/// @origin d2rloader
/// @since 0.6.0
enum class FunctionKind : uint32_t {
	/// No function is named. D2RLoader uses this value in a result that has no function.
	Unknown          = 0,
	/// The game code runs without a change by D2RLoader. A call and a hook at the old address work.
	Native           = 1,
	/// The game code runs, and D2RLoader changed bytes inside the function. A call works. A hook works outside
	/// the changed bytes.
	NativePatched    = 2,
	/// D2RCore code runs. The old entry jumps to it, so a call and an inline hook at the old address work. The
	/// rest of the old body does not run, and D2RLoader refuses a site hook in the function: use a function wrap.
	ReplacedCallable = 3,
	/// D2RCore code runs, and the old body is filled with breakpoint instructions. A call of the old address
	/// stops the game. D2RLoader refuses a hook inside the function: use a function wrap.
	Replaced         = 4,
	/// D2RLoader sent the callers in the game image to its own code. The old body stays and runs only when
	/// D2RLoader calls it. A call of the old address works. A hook or a wrap at the old address runs only for
	/// those calls of D2RLoader, not for the calls of the game.
	Redirected       = 5,
};

// The patch functions of PluginContext change game bytes at once. D2RLoader runs each one as a transaction of
// MutationService with one operation, and restores the bytes when the plugin unloads. Prefer a transaction of
// MutationService: it applies several changes together, gives the reason of a refusal, and can be reverted.
using PatchBytesFn         = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, const void* bytes, uint32_t size) noexcept;
using PatchFillFn          = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t value, uint32_t size) noexcept;
using PatchWriteFn         = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t value, uint32_t size) noexcept;
// The source RVA must be inside the loaded D2R.exe image. The target is inside the image, or inside the module of
// the calling plugin (its address minus the base of D2R.exe). For a plugin target D2RLoader makes the relay slot.
using PatchRel32Fn         = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size, Rel32PatchKind kind) noexcept;
using CheckExpectedBytesFn = bool(__cdecl*)(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize) noexcept;

}
