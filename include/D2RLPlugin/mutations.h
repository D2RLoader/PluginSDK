#pragma once

#include <D2RLPlugin/patching.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Mutations {

// A mutation is a byte patch, inline hook, function wrap, site hook, or image
// relay. Commit applies the staged mutations as a group. If commit fails,
// D2RLoader tries to restore patches and hooks. Rollback can fail and does not
// clear written relay bytes.
//
// A function wrap runs plugin code in place of a whole game function, also when
// D2RLoader replaced that function. A site hook runs a callback with the
// registers at one instruction inside a game function. Several plugins can wrap
// one function or hook one site. Use an inline hook only when neither fits.
//
// An image relay is a 16-byte slot inside D2R.exe that jumps to plugin code.
// Use it when a relative call or jump must reach a function outside D2R.exe:
// stage the relay, then stage a relative patch whose targetRva is the returned
// relay RVA. A relative patch may target a relay slot only when the same plugin
// staged it in the same transaction, or wrote it in an earlier transaction that
// is still committed. Only relay operations can write inside the relay section.
/// Identifies a transaction that D2RLoader created for the plugin through beginTransaction.
///
/// Use it to stage operations, commit the transaction, or cancel it. InvalidTransactionHandle identifies no transaction.
/// @origin d2rloader
/// @since 0.3.0
using TransactionHandle = uint64_t;
/// Identifies an operation staged in a transaction. Use it to match a commit failure to a staged operation.
/// For an inline hook, also pass it to getInlineHookOriginal. InvalidOperationHandle identifies no operation.
/// @origin d2rloader
/// @since 0.3.0
using OperationHandle   = uint64_t;

inline constexpr TransactionHandle InvalidTransactionHandle = 0;
inline constexpr OperationHandle   InvalidOperationHandle   = 0;
inline constexpr uint32_t          MaxPatchSize             = 1U * 1'024U * 1'024U;
// Function wraps and site hooks that one load of a plugin can hold, staged or committed.
inline constexpr uint32_t          MaxFunctionWraps         = 256;
inline constexpr uint32_t          MaxSiteHooks             = 256;
// Wrap layers of all plugins on one function.
inline constexpr uint32_t          MaxFunctionWrapLayers    = 64;
// Bytes of whole instructions that a site hook displaces.
inline constexpr uint32_t          MinSiteHookSize          = 5;
inline constexpr uint32_t          MaxSiteHookSize          = 32;

/// Reports the outcome of a mutation service call.
/// @origin d2rloader
/// @since 0.3.0
enum class Result : uint32_t {
	/// The requested action completed.
	Success               = 0,
	/// A required argument is missing, an input fails validation, or an output cannot be initialized.
	InvalidArgument       = 1,
	/// The requested feature or options are not available for this call.
	Unsupported           = 2,
	/// D2RLoader could not obtain access for a loading or active plugin.
	OwnerInactive         = 3,
	/// The plugin has no matching transaction, or the requested inline hook is not in that transaction.
	NotFound              = 4,
	/// The transaction state prevents this action, or the transaction is empty at commit.
	InvalidState          = 5,
	/// An operation overlaps another operation in this transaction or a conflicting modification.
	Conflict              = 6,
	/// The current bytes do not match the bytes that the operation expected.
	ExpectedBytesMismatch = 7,
	/// D2RLoader could not perform the work, for example because it reached a relay limit or could not read game bytes.
	Unavailable           = 8,
	/// Commit could not apply the transaction, but rollback succeeded. Read failureReason for the cause.
	CommitFailed          = 9,
	/// D2RLoader could not restore all patches and hooks after a commit failure or during a cleanup retry.
	RollbackFailed        = 10,
	/// D2RLoader caught a fault when it read input or wrote output.
	CallbackFault         = 11,
	/// The plugin holds the maximum count of function wraps or site hooks, or the function has the maximum count
	/// of wrap layers.
	/// @since 0.6.0
	LimitReached          = 12,
};

/// Reports the specific cause of a commit failure when D2RLoader has one.
/// @origin d2rloader
/// @since 0.3.0
enum class FailureReason : uint32_t {
	/// No specific failure reason is available. A successful commit also uses this value.
	None                   = 0,
	/// The transaction has no staged operations.
	EmptyTransaction       = 1,
	/// Commit could not resolve or read a patch range, reach a relative target, or accept the relay range.
	InvalidRange           = 2,
	/// A staged range overlaps another staged range or an existing modification that still conflicts.
	Overlap                = 3,
	/// The bytes already at the operation's address differ from its expected bytes.
	ExpectedBytesMismatch  = 4,
	/// D2RLoader could not obtain native hook access for a transaction with an inline hook.
	NativeHooksRequired    = 5,
	/// D2RLoader could not initialize inline hooks or create a requested hook.
	HookPreparationFailed  = 6,
	/// D2RLoader could not write a patch or relay slot.
	MemoryWriteFailed      = 7,
	/// D2RLoader could not schedule or enable the prepared hooks.
	HookEnableFailed       = 8,
	/// D2RLoader could not record an applied operation for diagnostics.
	TrackingFailed         = 9,
	/// Commit failed and D2RLoader could not remove all hooks or restore all patch bytes.
	RollbackFailed         = 10,
	/// The range is inside a function that D2RLoader replaced. functionStartRva and functionKind of CommitResult
	/// name the function. Use a function wrap.
	/// @since 0.6.0
	ReplacedByLoader       = 11,
	/// The bytes differ from the expected bytes because D2RLoader patched them.
	/// @since 0.6.0
	ChangedByLoader        = 12,
	/// A change of another plugin is in the range. ownerPluginId of CommitResult names that plugin.
	/// @since 0.6.0
	ChangedByPlugin        = 13,
	/// The replacement that D2RLoader has for the function does not have the revision that the wrap expects.
	/// @since 0.6.0
	RevisionMismatch       = 14,
	/// The address of a function wrap is not the start of a function, or D2RLoader does not permit a wrap of
	/// that function.
	/// @since 0.6.0
	NotWrappable           = 15,
	/// D2RLoader cannot move the instructions that a site hook displaces, or the expected bytes do not end at
	/// the end of an instruction.
	/// @since 0.6.0
	UnsupportedInstruction = 16,
};

/// Describes whether D2RLoader reports that a failed commit left the original state restored.
/// @origin d2rloader
/// @since 0.3.0
enum class CommitFlags : uint32_t {
	/// No restoration flag is set. A successful commit uses this value.
	None                  = 0,
	/// No patch or hook from the failed commit remains active. This flag does not mean that relay bytes were cleared.
	OriginalStateRestored = 1U << 0,
};

constexpr auto operator |(CommitFlags left, CommitFlags right) noexcept -> CommitFlags {
	return static_cast<CommitFlags>(static_cast<uint32_t>(left) | static_cast<uint32_t>(right));
}

constexpr auto HasFlag(CommitFlags value, CommitFlags flag) noexcept -> bool {
	return (static_cast<uint32_t>(value) & static_cast<uint32_t>(flag)) != 0;
}

/// Describes a replacement of game bytes. The plugin fills this structure for stageBytePatch.
///
/// D2RLoader copies both byte arrays before stageBytePatch returns. The arrays must have the same size.
/// @origin d2rloader
/// @since 0.3.0
struct BytePatchRequest {
	/// The size of this structure in bytes. Set it to BytePatchRequestSize.
	uint32_t    structSize;
	/// Byte patch flags. Set this field to zero.
	uint32_t    flags;
	/// The byte offset from the base of D2R.exe at which to replace the bytes.
	uint64_t    rva;
	/// The original bytes to compare at commit. Supply a nonnull pointer to expectedSize bytes.
	const void* expected;
	/// The number of bytes in expected. Set it to size.
	uint32_t    expectedSize;
	/// Reserved for future use. Set this field to zero.
	uint32_t    reserved;
	/// The replacement bytes to write at commit. Supply a nonnull pointer to size bytes.
	const void* bytes;
	/// The number of replacement bytes. Supply 1 through MaxPatchSize bytes (1 MiB).
	uint32_t    size;
	/// Reserved for future use. Set this field to zero.
	uint32_t    reserved2;
};

/// Describes a near relative call or jump. The plugin fills this structure for stageRel32Patch.
///
/// D2RLoader copies the expected bytes before stageRel32Patch returns. Commit writes the five-byte instruction
/// and fills any remaining bytes in the patch with NOPs.
/// @origin d2rloader
/// @since 0.3.0
struct Rel32PatchRequest {
	/// The size of this structure in bytes. Set it to Rel32PatchRequestSize.
	uint32_t       structSize;
	/// Relative patch flags. Set this field to zero.
	uint32_t       flags;
	/// The byte offset from the base of D2R.exe at which to write the instruction.
	uint64_t       rva;
	/// The original bytes for the entire patch range. Supply a nonnull pointer to expectedSize bytes.
	const void*    expected;
	/// The number of bytes in expected. It must match size, even if commit replaces part of the range with NOPs.
	uint32_t       expectedSize;
	/// The instruction to write. Select Call or Jump.
	Rel32PatchKind kind;
	/// The destination as a byte offset from the base of D2R.exe. Use a relay RVA for a destination outside D2R.exe.
	/// The same plugin must have staged the relay in this transaction or written it in one that is still committed.
	/// A destination inside the module of the calling plugin needs no relay: give its address minus the base of
	/// D2R.exe. D2RLoader then stages the relay slot itself, and the slot counts toward the limit of the plugin.
	uint64_t       targetRva;
	/// The total number of bytes to write, including the instruction and any NOPs. Supply 5 through MaxPatchSize bytes.
	uint32_t       size;
	/// Reserved for future use. Set this field to zero.
	uint32_t       reserved;
};

/// Describes an inline hook. The plugin fills this structure for stageInlineHook.
///
/// The plugin must declare PluginFlags::NativeHooks. D2RLoader copies the expected bytes during staging.
/// After commit succeeds, use getInlineHookOriginal for a function pointer that calls the original code.
/// @origin d2rloader
/// @since 0.3.0
struct InlineHookRequest {
	/// The size of this structure in bytes. Set it to InlineHookRequestSize.
	uint32_t    structSize;
	/// Inline hook flags. Set this field to zero.
	uint32_t    flags;
	/// The byte offset from the base of D2R.exe at which to install the hook.
	uint64_t    rva;
	/// The original code bytes to check before installing the hook. The pointer must not be null.
	const void* expected;
	/// The number of original code bytes to check. Supply 5 through MaxPatchSize bytes.
	uint32_t    expectedSize;
	/// Reserved for future use. Set this field to zero.
	uint32_t    reserved;
	/// The address of the plugin's hook function. It must not be null.
	void*       target;
	/// Reserved for future use. Set this field to zero.
	uintptr_t   reserved2;
};

/// Describes an image relay that jumps to an executable address. The plugin fills this structure for stageRelay.
///
/// A relay occupies a 16-byte slot in D2R.exe. Only relay operations can write inside the relay section.
/// Each plugin load can use up to 256 slots.
/// Cancel frees slots that D2RLoader has not started writing. Once a write starts, D2RLoader never reuses that slot
/// in the same process, even after rollback or unload. It counts toward the limit until the plugin loads again.
/// @origin d2rloader
/// @since 0.5.0
struct RelayRequest {
	/// The size of this structure in bytes. Set it to RelayRequestSize.
	uint32_t    structSize;
	/// Relay flags. Set this field to zero.
	uint32_t    flags;
	/// The destination address, usually a plugin function. It must point to committed executable memory.
	const void* target;
};

/// Describes a function wrap. The plugin fills this structure for stageFunctionWrap.
///
/// Except for Redirected, the wrapper runs in place of the function for calls from D2R.exe. A wrap does not
/// guarantee that a caller exists. Use the pointer from getFunctionWrapNext to continue, with the same or changed
/// arguments. The wrapper can change the result. A wrapper that does not call that pointer replaces the function.
///
/// Several plugins can wrap one function. A higher priority runs first. For an equal priority, the plugin that
/// loaded first runs first, then the wrap that was committed first. The last layer continues with the code that
/// ran before the first wrap: the game function, or the replacement of D2RLoader. A wrap works for each
/// FunctionKind. An inline hook at the start of a native function is a layer with priority 0.
///
/// Direct calls from D2RLoader to its own replacement bypass the wrapper. For FunctionKind::Redirected the wrap
/// is at the old game entry. It runs when D2RLoader calls the old function, not when the game calls the redirect.
/// D2RLoader cannot catch a fault in a wrapper, because the game calls it directly.
/// @origin d2rloader
/// @since 0.6.0
struct FunctionWrapRequest {
	/// The size of this structure in bytes. Set it to FunctionWrapRequestSize.
	uint32_t structSize;
	/// Function wrap flags. Set this field to zero.
	uint32_t flags;
	/// The place of the wrapper among the wrappers of the function. A higher value runs first.
	int32_t  priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t reserved;
	/// The start of the function, as a byte offset from the base of D2R.exe. For a function that D2RLoader
	/// replaced, give the address of the game function, not an address of D2RCore.
	uint64_t functionRva;
	/// The revision of the replacement that the plugin reviewed, from FunctionInfo. Commit refuses a different
	/// revision. Zero accepts each revision and each native function.
	uint32_t expectedRevision;
	/// Reserved for future use. Set this field to zero.
	uint32_t reserved2;
	/// The wrapper: a function with the calling convention, the arguments, and the result of the game function.
	/// It must not be null. Keep it valid until the transaction is reverted or the plugin unloads.
	void*    wrapper;
};

/// A 128-bit XMM register in a SiteContext.
/// @origin d2rloader
/// @since 0.6.0
struct SiteVector {
	/// Bits 0 to 63 of the register.
	uint64_t low;
	/// Bits 64 to 127 of the register.
	uint64_t high;
};

/// The registers of the game thread at a site hook. D2RLoader fills it and gives it to a SiteHookCallback.
///
/// The callback can change each general register except rsp, each XMM register, and the status flags. D2RLoader
/// loads the changed values before the game continues. The pointer is valid only during the callback.
///
/// D2RLoader keeps the upper halves of the YMM registers, and the callback cannot change them. It does not keep
/// AVX-512 state.
/// @origin d2rloader
/// @since 0.6.0
struct SiteContext {
	/// The size of this structure in bytes. D2RLoader sets it to SiteContextSize.
	uint32_t   structSize;
	/// Flags of the context. D2RLoader sets this field to zero.
	uint32_t   flags;
	/// The address of the hooked instruction, as a byte offset from the base of D2R.exe. A change has no effect.
	uint64_t   rva;
	/// Zero before the first callback. Each later callback sees the previous choice and can replace it or clear it
	/// to zero. D2RLoader checks only the final value. Zero or a rejected value runs the displaced instructions.
	/// An accepted nonzero value skips them and resumes at that RVA. It must be in the same unwind fragment as the site,
	/// from its start up to but not including its end. Without a fragment, only zero works. Of the displaced bytes,
	/// only the first is in range. Choosing the site itself can enter the hook again. D2RLoader checks these ranges
	/// only. The plugin must verify that the destination starts an instruction.
	uint64_t   resumeRva;
	/// The RFLAGS value at the site. D2RLoader loads only the status flags CF, PF, AF, ZF, SF, and OF from it.
	uint64_t   rflags;
	/// The RAX register.
	uint64_t   rax;
	/// The RCX register.
	uint64_t   rcx;
	/// The RDX register.
	uint64_t   rdx;
	/// The RBX register.
	uint64_t   rbx;
	/// The stack pointer at the site. Read the stack of the game function through it. A change has no effect.
	uint64_t   rsp;
	/// The RBP register.
	uint64_t   rbp;
	/// The RSI register.
	uint64_t   rsi;
	/// The RDI register.
	uint64_t   rdi;
	/// The R8 register.
	uint64_t   r8;
	/// The R9 register.
	uint64_t   r9;
	/// The R10 register.
	uint64_t   r10;
	/// The R11 register.
	uint64_t   r11;
	/// The R12 register.
	uint64_t   r12;
	/// The R13 register.
	uint64_t   r13;
	/// The R14 register.
	uint64_t   r14;
	/// The R15 register.
	uint64_t   r15;
	/// The registers XMM0 to XMM15.
	SiteVector xmm[16];
};

/// Runs at a site hook, before the displaced instructions, on the thread that runs the hooked game code.
///
/// The callback must return quickly and must not unload its plugin. D2RLoader catches a fault in the callback,
/// writes the plugin ID to the log, restores the registers of before the callback, and does not call this
/// registration again. A fault does not stop the game.
/// @param site The registers at the site. The callback can change them. The pointer is valid only during the call.
/// @param userData The pointer that the plugin gave in SiteHookRequest.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using SiteHookCallback = void(__cdecl*)(SiteContext* site, void* userData) noexcept;

/// Describes a site hook. The plugin fills this structure for stageSiteHook.
///
/// A site hook runs a callback at one instruction inside a function of D2R.exe. D2RLoader generates the code that
/// saves the registers, calls the callback, loads the registers, runs the displaced instructions, and continues.
/// It also registers the unwind data of that code, so a crash report and an exception pass through it. The plugin
/// allocates no memory.
///
/// Several plugins can hook one site when rva and the expected bytes are equal. The callbacks run by priority,
/// then by plugin load order, then by commit order. The site must be in the code of the game, outside each
/// function that D2RLoader replaced and outside the sections that D2RLoader added. An exception in a displaced
/// instruction, or one that passes through a displaced call instruction, does not reach an exception handler of
/// the hooked function.
///
/// Two limits apply to each site. D2RLoader does not check them:
/// - No game code may jump into the middle of the site. D2RLoader writes a 5-byte call at the start of the site and
///   int3 bytes in the rest of the range, so a jump to a later displaced instruction stops the game.
/// - The generated code does not support user-mode CET shadow stacks. It enters with a call that does not return
///   and resumes with ret. D2R.exe does not turn on shadow stacks today.
///
/// D2RLoader catches a fault in the callback and writes the plugin ID to the log. After its first fault, the
/// callback of this registration is not called again. The game continues.
/// @origin d2rloader
/// @since 0.6.0
struct SiteHookRequest {
	/// The size of this structure in bytes. Set it to SiteHookRequestSize.
	uint32_t         structSize;
	/// Site hook flags. Set this field to zero.
	uint32_t         flags;
	/// The place of the callback among the callbacks of the site. A higher value runs first.
	int32_t          priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t         reserved;
	/// The address of the first displaced instruction, as a byte offset from the base of D2R.exe.
	uint64_t         rva;
	/// The bytes of the instructions that the hook displaces. Supply a nonnull pointer to expectedSize bytes.
	/// D2RLoader copies them during staging.
	const void*      expectedBytes;
	/// The number of bytes in expectedBytes: MinSiteHookSize (5) to MaxSiteHookSize (32) bytes of whole
	/// instructions.
	uint32_t         expectedSize;
	/// Reserved for future use. Set this field to zero.
	uint32_t         reserved2;
	/// The function to call at the site. It must not be null.
	SiteHookCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to the callback. It can be null.
	void*            userData;
};

/// Receives the result of commit. The plugin sets structSize, and D2RLoader fills the structure.
///
/// Check the return value as well. D2RLoader can fail to read or write the result structure.
///
/// D2RLoader fills the fields that structSize covers. A caller that sets structSize to less than CommitResultSize
/// gets ExpectedBytesMismatch or Overlap as failureReason in place of ReplacedByLoader, ChangedByLoader, and
/// ChangedByPlugin.
/// @origin d2rloader
/// @since 0.3.0
struct CommitResult {
	/// The size of this structure in bytes. Set it to CommitResultSize before calling commit.
	uint32_t        structSize;
	/// Reports whether the original patch and hook state is restored after failure. Success sets flags to None.
	/// D2RLoader does not clear bytes once it starts writing a relay slot, even if the commit fails.
	CommitFlags     flags;
	/// The outcome that D2RLoader wrote for this commit attempt.
	Result          result;
	/// A more specific cause of a failure, or FailureReason::None when no specific cause is available.
	FailureReason   failureReason;
	/// The handle of the operation associated with the failure, or InvalidOperationHandle if none was identified.
	OperationHandle operation;
	/// For ReplacedByLoader, the start of the replaced function as a byte offset from the base of D2R.exe.
	/// Otherwise zero.
	/// @since 0.6.0
	uint64_t        functionStartRva;
	/// For ReplacedByLoader, the kind of the replaced function. Otherwise FunctionKind::Unknown.
	/// @since 0.6.0
	FunctionKind    functionKind;
	/// Reserved for future use. D2RLoader sets this field to zero.
	/// @since 0.6.0
	uint32_t        reserved;
	/// For ChangedByPlugin, the null-terminated ID of the plugin that changed the bytes. When several plugins
	/// changed them, it is the first that D2RLoader found. Otherwise an empty string.
	/// @since 0.6.0
	char            ownerPluginId[64];
};

inline constexpr uint32_t BytePatchRequestSize            = static_cast<uint32_t>(sizeof(BytePatchRequest));
inline constexpr uint32_t BytePatchRequestRequiredSize    = BytePatchRequestSize;
inline constexpr uint32_t Rel32PatchRequestSize           = static_cast<uint32_t>(sizeof(Rel32PatchRequest));
inline constexpr uint32_t Rel32PatchRequestRequiredSize   = Rel32PatchRequestSize;
inline constexpr uint32_t InlineHookRequestSize           = static_cast<uint32_t>(sizeof(InlineHookRequest));
inline constexpr uint32_t InlineHookRequestRequiredSize   = InlineHookRequestSize;
inline constexpr uint32_t RelayRequestSize                = static_cast<uint32_t>(sizeof(RelayRequest));
inline constexpr uint32_t RelayRequestRequiredSize        = RelayRequestSize;
inline constexpr uint32_t FunctionWrapRequestSize         = static_cast<uint32_t>(sizeof(FunctionWrapRequest));
inline constexpr uint32_t FunctionWrapRequestRequiredSize = FunctionWrapRequestSize;
inline constexpr uint32_t SiteHookRequestSize             = static_cast<uint32_t>(sizeof(SiteHookRequest));
inline constexpr uint32_t SiteHookRequestRequiredSize     = SiteHookRequestSize;
inline constexpr uint32_t SiteContextSize                 = static_cast<uint32_t>(sizeof(SiteContext));
inline constexpr uint32_t CommitResultSize                = static_cast<uint32_t>(sizeof(CommitResult));
inline constexpr uint32_t CommitResultRequiredSize        = static_cast<uint32_t>(offsetof(CommitResult, operation) + sizeof(OperationHandle));

using BeginTransactionFn      = Result(__cdecl*)(const PluginContext* context, TransactionHandle* transaction) noexcept;
using StageBytePatchFn        = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const BytePatchRequest* request, OperationHandle* operation) noexcept;
using StageRel32PatchFn       = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const Rel32PatchRequest* request, OperationHandle* operation) noexcept;
using StageInlineHookFn       = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const InlineHookRequest* request, OperationHandle* operation) noexcept;
using CommitFn                = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, CommitResult* result) noexcept;
using GetInlineHookOriginalFn = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, OperationHandle operation, void** original) noexcept;
using CancelTransactionFn     = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction) noexcept;
using StageRelayFn            = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const RelayRequest* request, OperationHandle* operation, uint64_t* relayRva) noexcept;
using StageFunctionWrapFn     = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const FunctionWrapRequest* request, OperationHandle* operation) noexcept;
using GetFunctionWrapNextFn   = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, OperationHandle operation, void** next) noexcept;
using StageSiteHookFn         = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const SiteHookRequest* request, OperationHandle* operation) noexcept;
using RevertTransactionFn     = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(FailureReason) == sizeof(uint32_t));
static_assert(sizeof(CommitFlags) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<BytePatchRequest> && std::is_trivially_copyable_v<BytePatchRequest>);
static_assert(std::is_standard_layout_v<Rel32PatchRequest> && std::is_trivially_copyable_v<Rel32PatchRequest>);
static_assert(std::is_standard_layout_v<InlineHookRequest> && std::is_trivially_copyable_v<InlineHookRequest>);
static_assert(std::is_standard_layout_v<RelayRequest> && std::is_trivially_copyable_v<RelayRequest>);
static_assert(std::is_standard_layout_v<CommitResult> && std::is_trivially_copyable_v<CommitResult>);
static_assert(sizeof(BytePatchRequest) == 48);
static_assert(sizeof(Rel32PatchRequest) == 48);
static_assert(sizeof(InlineHookRequest) == 48);
static_assert(sizeof(RelayRequest) == 16);
static_assert(offsetof(RelayRequest, target) == 8);
static_assert(std::is_standard_layout_v<FunctionWrapRequest> && std::is_trivially_copyable_v<FunctionWrapRequest>);
static_assert(std::is_standard_layout_v<SiteHookRequest> && std::is_trivially_copyable_v<SiteHookRequest>);
static_assert(std::is_standard_layout_v<SiteContext> && std::is_trivially_copyable_v<SiteContext>);
static_assert(sizeof(FunctionWrapRequest) == 40);
static_assert(offsetof(FunctionWrapRequest, functionRva) == 16);
static_assert(offsetof(FunctionWrapRequest, wrapper) == 32);
static_assert(sizeof(SiteHookRequest) == 56);
static_assert(offsetof(SiteHookRequest, expectedBytes) == 24);
static_assert(offsetof(SiteHookRequest, callback) == 40);
static_assert(sizeof(SiteVector) == 16);
static_assert(sizeof(SiteContext) == 416);
static_assert(offsetof(SiteContext, rflags) == 24);
static_assert(offsetof(SiteContext, rax) == 32);
static_assert(offsetof(SiteContext, rsp) == 64);
static_assert(offsetof(SiteContext, r15) == 152);
static_assert(offsetof(SiteContext, xmm) == 160);
static_assert(CommitResultRequiredSize == 24);
static_assert(offsetof(CommitResult, functionStartRva) == 24);
static_assert(offsetof(CommitResult, functionKind) == 32);
static_assert(offsetof(CommitResult, ownerPluginId) == 40);
static_assert(sizeof(CommitResult) == 104);

}

struct MutationService {
	static constexpr ServiceId Id         = ServiceId::Mutation;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Starts an empty transaction owned by the calling plugin.
	/// @param context The plugin context. It must not be null.
	/// @param transaction A writable pointer that receives the transaction handle.
	/// @retval Success transaction has the new handle.
	/// @retval InvalidArgument context or transaction is null, or D2RLoader could not write InvalidTransactionHandle to
	/// transaction.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not write the new handle after it initialized transaction.
	/// @retval Unavailable D2RLoader caught a C++ exception while it created the transaction.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::BeginTransactionFn beginTransaction;

	/// Stages a byte patch. It copies the request and both byte arrays without changing game memory.
	/// @param context The plugin context. It must not be null.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param request The patch request. Set structSize to BytePatchRequestSize. Both arrays must be the same size,
	/// from 1 byte to 1 MiB.
	/// @param operation A writable pointer that receives the staged operation handle.
	/// @retval Success The patch is staged and operation has its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero.
	/// @retval InvalidArgument context, request, operation, expected, or bytes is null, structSize is too small,
	/// the sizes do not match or are outside the allowed range, or D2RLoader could not initialize operation.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction no longer accepts staged operations.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read the request or a byte array, or could not write the new handle.
	/// @retval Unavailable D2RLoader caught a C++ exception while it staged the patch.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::StageBytePatchFn stageBytePatch;

	/// Stages a near relative call or jump. It copies the request and expected bytes without changing game memory.
	///
	/// Both RVAs must be inside D2R.exe. Use stageRelay for a destination outside the image. A relay target must start
	/// at a slot that this plugin staged in this transaction or wrote in an earlier transaction that is still committed.
	/// Commit checks these rules and fills any bytes after the five-byte instruction with NOPs.
	/// @param context The plugin context. It must not be null.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param request The patch request. Set structSize to Rel32PatchRequestSize. Set size to 5 bytes through 1 MiB and make
	/// expectedSize match it.
	/// @param operation A writable pointer that receives the staged operation handle.
	/// @retval Success The patch is staged and operation has its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument context, request, operation, or expected is null, structSize is too small, kind is not
	/// Call or Jump, the sizes do not match or are outside the allowed range, or D2RLoader could not initialize operation.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction no longer accepts staged operations.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read the request or expected bytes, or could not write the new handle.
	/// @retval Unavailable D2RLoader caught a C++ exception while it staged the patch.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::StageRel32PatchFn stageRel32Patch;

	/// Stages an inline hook. It copies the request and expected bytes without changing game memory.
	///
	/// While the plugin loads, call it from the thread that loads the plugin. After commit succeeds, use
	/// getInlineHookOriginal to get a pointer that calls the original code.
	/// @param context The plugin context. The plugin must declare PluginFlags::NativeHooks.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param request The hook request. Set structSize to InlineHookRequestSize. Supply 5 bytes through 1 MiB of expected
	/// bytes and a non-null pointer to the hook function.
	/// @param operation A writable pointer that receives the staged operation handle.
	/// @retval Success The hook is staged and operation has its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero, the plugin did not declare PluginFlags::NativeHooks,
	/// or the call came from a different thread while the plugin loads.
	/// @retval InvalidArgument context, request, operation, expected, or target is null, structSize is too small,
	/// the size is outside the allowed range, or D2RLoader could not initialize operation.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction no longer accepts staged operations.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read the request or expected bytes, or could not write the new handle.
	/// @retval Unavailable D2RLoader caught a C++ exception while it staged the hook.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::StageInlineHookFn stageInlineHook;

	/// Validates and applies all staged operations in a transaction. A transaction can enter commit only once.
	///
	/// Check both the return value and the CommitResult. If an operation fails during application, D2RLoader tries to
	/// restore the changes, and rollback can fail. A relay slot keeps its bytes after rollback once D2RLoader starts
	/// writing it. Cancel the failed transaction to release it and retry any cleanup that is still necessary.
	///
	/// While the plugin loads, a commit with a staged inline hook, function wrap, or site hook must come from the
	/// thread that loads the plugin. D2RLoader writes one log line for a refused operation, with the name of the
	/// function when it knows it.
	/// @param context The plugin context. It must not be null.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param result A writable pointer that receives the outcome and, when available, the failure reason and operation
	/// handle. Set structSize to CommitResultSize before the call.
	/// @retval Success The transaction committed and all staged operations are active.
	/// @retval Conflict An operation overlaps another operation in this transaction, a committed or partially restored
	/// transaction, or an existing tracked modification. Also: an inline hook or a site hook is inside a function
	/// that D2RLoader replaced, a site hook overlaps a site hook with a different range or different bytes, or a
	/// function wrap expects a different revision.
	/// @retval ExpectedBytesMismatch The bytes at an operation's address do not match its expected bytes.
	/// @retval CommitFailed Hook preparation, a memory write, hook activation, or change tracking failed.
	/// The rollback succeeded.
	/// @retval RollbackFailed D2RLoader could not restore the changes after a commit failure.
	/// @retval Unsupported The transaction has an inline hook, function wrap, or site hook, and the plugin did not
	/// declare PluginFlags::NativeHooks or the call came from a different thread while the plugin loads. Also: a
	/// function wrap names an address that D2RLoader cannot wrap, or D2RLoader cannot move the instructions of a
	/// site hook.
	/// @retval LimitReached A function already has 64 wrap layers.
	/// @retval InvalidArgument context or result is null, structSize is too small, an address is outside D2R.exe,
	/// a patch violates the relay slot rules, a site hook is outside the code of the game, or a relative target is
	/// out of reach.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction is empty or is no longer in the staging state.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read or write the result. If application succeeded, it attempts to undo it.
	/// @retval Unavailable D2RLoader could not read the current bytes or caught a C++ exception during commit.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::CommitFn commit;

	/// Gets the pointer that calls the original code for an inline hook. It is available only after commit succeeds.
	/// @param context The plugin context. It must not be null.
	/// @param transaction The handle of the committed transaction.
	/// @param operation The handle from stageInlineHook for this transaction.
	/// @param original A writable pointer that receives the pointer to call the original code.
	/// @retval Success original has the pointer to call the original code.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin, or operation is not an inline hook
	/// in this transaction.
	/// @retval InvalidState The transaction did not commit successfully.
	/// @retval InvalidArgument context or original is null, or D2RLoader could not initialize original to null.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not write the original pointer after it initialized original.
	/// @retval Unavailable D2RLoader caught a C++ exception while it retrieved the pointer.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::GetInlineHookOriginalFn getInlineHookOriginal;

	/// Cancels a transaction that did not commit. It retries cleanup if an earlier rollback failed.
	///
	/// Cancel frees unwritten relay slots. The changes of a committed transaction remain until revertTransaction
	/// or until the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param transaction The handle of the transaction to cancel.
	/// @retval Success D2RLoader removed the transaction.
	/// @retval InvalidState The transaction committed or is committing.
	/// @retval RollbackFailed D2RLoader could not complete the cleanup. The transaction remains available for a retry.
	/// @retval InvalidArgument context is null.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval Unavailable D2RLoader caught a C++ exception while it canceled the transaction.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::CancelTransactionFn cancelTransaction;

	/// Reserves a 16-byte slot in the .relays section of D2R.exe and returns its RVA at once. The slot jumps to the
	/// requested target after commit writes it.
	///
	/// Use the returned RVA as the target of a relative patch in the same transaction. Commit writes the slot before the
	/// patches that use it. Only a relay operation can write inside the relay section.
	///
	/// Each load of a plugin can use up to 256 slots. A slot that D2RLoader starts writing keeps its bytes after
	/// rollback or unload. D2RLoader never reuses it in the same process. It counts toward the limit until the next load.
	/// @param context The plugin context. It must not be null.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param request The relay request. Set structSize to RelayRequestSize and target to an address in committed executable
	/// memory.
	/// @param operation A writable pointer that receives the staged operation handle.
	/// @param relayRva A writable pointer that receives the slot's byte offset from the base of D2R.exe.
	/// @retval Success operation has the staged operation handle and relayRva has the slot's RVA.
	/// @retval Unsupported The relay pool is not available.
	/// @retval InvalidArgument context, request, operation, or relayRva is null, structSize is too small, flags is not zero,
	/// target is not in committed executable memory, or D2RLoader could not initialize an output.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction no longer accepts staged operations.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read the request or write the final operation handle or relay RVA.
	/// @retval Unavailable The plugin reached its relay limit, the pool has no free slot, or a C++ exception occurred.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.5.0
	Mutations::StageRelayFn stageRelay;

	/// Stages a function wrap. It copies the request without changing game memory.
	///
	/// Commit checks the function: its address must be the start of a function that D2RLoader permits to wrap, and
	/// its revision must match expectedRevision when that is not zero. After commit succeeds, use getFunctionWrapNext
	/// for the pointer that continues the call. While the plugin loads, call it from the thread that loads the plugin.
	///
	/// A plugin can hold up to 256 function wraps, staged or committed. One function can have up to 64 layers of all
	/// plugins.
	/// @param context The plugin context. The plugin must declare PluginFlags::NativeHooks.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param request The wrap request. Set structSize to FunctionWrapRequestSize and wrapper to a function with the
	/// ABI of the game function.
	/// @param operation A writable pointer that receives the staged operation handle.
	/// @retval Success The wrap is staged and operation has its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero, the plugin did not declare PluginFlags::NativeHooks,
	/// or the call came from a different thread while the plugin loads.
	/// @retval InvalidArgument context, request, operation, or wrapper is null, structSize is too small, or D2RLoader
	/// could not initialize operation.
	/// @retval LimitReached The plugin already holds 256 function wraps.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction no longer accepts staged operations.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read the request or could not write the new handle.
	/// @retval Unavailable D2RLoader caught a C++ exception while it staged the wrap.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Mutations::StageFunctionWrapFn stageFunctionWrap;

	/// Gets the pointer that continues a wrapped call: the next wrapper of the function, or the function itself.
	///
	/// The pointer is available only after commit succeeds. It has the ABI of the game function. It does not change
	/// while the wrap exists, also when another plugin adds or removes a layer. Do not call it after the transaction
	/// is reverted.
	/// @param context The plugin context. It must not be null.
	/// @param transaction The handle of the committed transaction.
	/// @param operation The handle from stageFunctionWrap for this transaction.
	/// @param next A writable pointer that receives the pointer to call.
	/// @retval Success next has the pointer to call.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin, or operation is not a function
	/// wrap in this transaction.
	/// @retval InvalidState The transaction did not commit successfully.
	/// @retval InvalidArgument context or next is null, or D2RLoader could not initialize next to null.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not write the pointer after it initialized next.
	/// @retval Unavailable D2RLoader caught a C++ exception while it retrieved the pointer.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Mutations::GetFunctionWrapNextFn getFunctionWrapNext;

	/// Stages a site hook. It copies the request and the expected bytes without changing game memory.
	///
	/// Commit checks the site: the bytes must match, the range must hold whole instructions that D2RLoader can move,
	/// and it must be in the code of the game, outside each function that D2RLoader replaced. Commit does not check
	/// for a jump into the middle of the site or for shadow stacks: see SiteHookRequest. While the plugin loads, call
	/// it from the thread that loads the plugin.
	///
	/// A plugin can hold up to 256 site hooks, staged or committed.
	/// @param context The plugin context. The plugin must declare PluginFlags::NativeHooks.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param request The site hook request. Set structSize to SiteHookRequestSize. Supply 5 to 32 expected bytes and
	/// a non-null callback.
	/// @param operation A writable pointer that receives the staged operation handle.
	/// @retval Success The site hook is staged and operation has its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero, the plugin did not declare PluginFlags::NativeHooks,
	/// or the call came from a different thread while the plugin loads.
	/// @retval InvalidArgument context, request, operation, expectedBytes, or callback is null, structSize is too small,
	/// expectedSize is outside 5 to 32 bytes, or D2RLoader could not initialize operation.
	/// @retval LimitReached The plugin already holds 256 site hooks.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction no longer accepts staged operations.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read the request or expected bytes, or could not write the new handle.
	/// @retval Unavailable D2RLoader caught a C++ exception while it staged the site hook.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Mutations::StageSiteHookFn stageSiteHook;

	/// Removes the hooks, wraps, and site hooks of one committed transaction and restores its bytes, in reverse order.
	///
	/// A plugin can so turn a feature off while the game runs. The call waits until no other thread runs a site
	/// callback of the transaction, so do not hold a lock that such a callback takes. A thread that is inside a
	/// wrapper or a hook function of the transaction continues safely. A written relay slot keeps its bytes and
	/// counts toward the limit of the plugin. After Success the transaction handle is not valid.
	/// @param context The plugin context. It must not be null.
	/// @param transaction The handle of a committed transaction of the plugin.
	/// @retval Success D2RLoader restored each change and removed the transaction.
	/// @retval InvalidState The transaction is not committed. Use cancelTransaction for it.
	/// @retval RollbackFailed D2RLoader could not restore each change. The transaction remains. Call
	/// cancelTransaction to try the cleanup again.
	/// @retval InvalidArgument context is null.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval Unavailable D2RLoader caught a C++ exception while it reverted the transaction.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Mutations::RevertTransactionFn revertTransaction;
};

inline constexpr uint32_t MutationServiceSize                        = static_cast<uint32_t>(sizeof(MutationService));
inline constexpr uint32_t MutationServiceRequiredSize                = static_cast<uint32_t>(offsetof(MutationService, cancelTransaction) + sizeof(Mutations::CancelTransactionFn));
inline constexpr uint32_t MutationServiceStageRelayFieldEnd          = static_cast<uint32_t>(offsetof(MutationService, stageRelay) + sizeof(Mutations::StageRelayFn));
inline constexpr uint32_t MutationServiceStageFunctionWrapFieldEnd   = static_cast<uint32_t>(offsetof(MutationService, stageFunctionWrap) + sizeof(Mutations::StageFunctionWrapFn));
inline constexpr uint32_t MutationServiceGetFunctionWrapNextFieldEnd = static_cast<uint32_t>(offsetof(MutationService, getFunctionWrapNext) + sizeof(Mutations::GetFunctionWrapNextFn));
inline constexpr uint32_t MutationServiceStageSiteHookFieldEnd       = static_cast<uint32_t>(offsetof(MutationService, stageSiteHook) + sizeof(Mutations::StageSiteHookFn));
inline constexpr uint32_t MutationServiceRevertTransactionFieldEnd   = static_cast<uint32_t>(offsetof(MutationService, revertTransaction) + sizeof(Mutations::RevertTransactionFn));

inline auto HasMutationServiceField(const MutationService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == MutationService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<MutationService> && std::is_trivially_copyable_v<MutationService>);
static_assert(sizeof(MutationService) == 104);
static_assert(MutationServiceRequiredSize == 64);
static_assert(MutationServiceStageRelayFieldEnd == 72);
static_assert(MutationServiceStageFunctionWrapFieldEnd == 80);
static_assert(MutationServiceGetFunctionWrapNextFieldEnd == 88);
static_assert(MutationServiceStageSiteHookFieldEnd == 96);
static_assert(MutationServiceRevertTransactionFieldEnd == 104);

}
