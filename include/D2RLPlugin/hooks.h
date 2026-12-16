#pragma once

#include <cstddef>
#include <cstdint>

namespace D2RL {

struct PluginContext;

/// Describes an inline hook that a plugin requests at an address in D2R.exe.
///
/// Fill this structure before you call installInlineHook. The plugin must set the NativeHooks flag in PluginInfo.
///
/// installInlineHook installs the hook at once, as a transaction of MutationService with one operation. Prefer
/// MutationService: stageFunctionWrap for a whole function, stageSiteHook for an instruction inside a function,
/// and stageInlineHook for each other case. A transaction gives the reason of a refusal and can be reverted.
/// @origin d2rloader
/// @since 0.2.0
struct InlineHookRegistration {
	/// The size of this structure in bytes. Set it to InlineHookRegistrationSize.
	uint32_t    registrationSize;
	/// Reserved flags. Set this field to zero.
	uint32_t    flags;
	/// The offset from the base of the loaded D2R.exe image. The checked range cannot be in the relay section.
	uint64_t    rva;
	/// The non-null buffer of expected game bytes. D2RLoader reads it during installation before it creates the hook.
	const void* expected;
	/// The nonzero number of bytes in expected to compare with the game image.
	uint32_t    expectedSize;
	/// The non-null replacement function that receives calls to the hooked address.
	void*       target;
	/// Optional output for the function pointer that calls through to the original code. Null skips this output.
	/// Use the pointer only after a successful installation and while the hook is installed. D2RLoader writes null
	/// to the output when the installation starts, so the output is null after a failure. When other plugins hook
	/// or wrap the same function, the pointer continues with the next layer of that function.
	void**      original;
	/// Reserved storage. Set all entries to zero.
	uintptr_t   reserved[4];
};

inline constexpr uint32_t InlineHookRegistrationSize         = static_cast<uint32_t>(sizeof(InlineHookRegistration));
inline constexpr uint32_t InlineHookRegistrationRequiredSize = static_cast<uint32_t>(offsetof(InlineHookRegistration, target) + sizeof(void*));
inline constexpr uint32_t InlineHookRegistrationOriginalSize = static_cast<uint32_t>(offsetof(InlineHookRegistration, original) + sizeof(void**));

inline auto HasInlineHookRegistrationField(const InlineHookRegistration* hook, uint32_t fieldEndOffset) noexcept -> bool {
	return hook != nullptr && hook->registrationSize >= fieldEndOffset;
}

inline auto InlineHookOriginal(const InlineHookRegistration* hook) noexcept -> void** {
	return HasInlineHookRegistrationField(hook, InlineHookRegistrationOriginalSize) ? hook->original : nullptr;
}

inline auto MakeInlineHook(uint64_t rva, const void* expected, uint32_t expectedSize, void* target, void** original = nullptr) noexcept -> InlineHookRegistration {
	return {
		.registrationSize = InlineHookRegistrationSize,
		.rva              = rva,
		.expected         = expected,
		.expectedSize     = expectedSize,
		.target           = target,
		.original         = original,
	};
}

using InstallInlineHookFn = bool(__cdecl*)(const PluginContext* ctx, const InlineHookRegistration* hook) noexcept;

}
