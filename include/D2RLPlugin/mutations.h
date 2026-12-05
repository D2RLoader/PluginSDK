#pragma once

#include <D2RLPlugin/patching.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Mutations {

// A mutation is a byte patch, inline hook, or image relay. A transaction applies
// every staged mutation together, or restores the original bytes when commit
// fails.
//
// An image relay is a 16-byte slot inside D2R.exe that jumps to plugin code.
// Use it when a relative call or jump must reach a function outside D2R.exe:
// stage the relay, then stage a relative patch whose targetRva is the returned
// relay RVA. A relative patch may target a relay slot only when the same plugin
// staged it in the same transaction, or wrote it in an earlier transaction that
// is still committed. No plugin may write inside the relay section.
using TransactionHandle = uint64_t;
using OperationHandle   = uint64_t;

inline constexpr TransactionHandle InvalidTransactionHandle = 0;
inline constexpr OperationHandle   InvalidOperationHandle   = 0;
inline constexpr uint32_t          MaxPatchSize             = 1U * 1'024U * 1'024U;

enum class Result : uint32_t {
	Success               = 0,
	InvalidArgument       = 1,
	Unsupported           = 2,
	OwnerInactive         = 3,
	NotFound              = 4,
	InvalidState          = 5,
	Conflict              = 6,
	ExpectedBytesMismatch = 7,
	Unavailable           = 8,
	CommitFailed          = 9,
	RollbackFailed        = 10,
	CallbackFault         = 11,
};

enum class FailureReason : uint32_t {
	None                  = 0,
	EmptyTransaction      = 1,
	InvalidRange          = 2,
	Overlap               = 3,
	ExpectedBytesMismatch = 4,
	NativeHooksRequired   = 5,
	HookPreparationFailed = 6,
	MemoryWriteFailed     = 7,
	HookEnableFailed      = 8,
	TrackingFailed        = 9,
	RollbackFailed        = 10,
};

enum class CommitFlags : uint32_t {
	None                  = 0,
	OriginalStateRestored = 1U << 0,
};

constexpr auto operator |(CommitFlags left, CommitFlags right) noexcept -> CommitFlags {
	return static_cast<CommitFlags>(static_cast<uint32_t>(left) | static_cast<uint32_t>(right));
}

constexpr auto HasFlag(CommitFlags value, CommitFlags flag) noexcept -> bool {
	return (static_cast<uint32_t>(value) & static_cast<uint32_t>(flag)) != 0;
}

// The service copies expected and replacement bytes before stagePatchBytes
// returns. Both sizes must match and cannot exceed MaxPatchSize. Set flags and
// reserved fields to zero.
struct BytePatchRequest {
	uint32_t    structSize;
	uint32_t    flags;
	uint64_t    rva;
	const void* expected;
	uint32_t    expectedSize;
	uint32_t    reserved;
	const void* bytes;
	uint32_t    size;
	uint32_t    reserved2;
};

// A relative patch writes a near call or jump followed by NOP bytes. The
// target is another RVA in D2R.exe, or a relay slot from stageRelay. Size must
// be at least 5 bytes. Set flags and reserved to zero.
struct Rel32PatchRequest {
	uint32_t       structSize;
	uint32_t       flags;
	uint64_t       rva;
	const void*    expected;
	uint32_t       expectedSize;
	Rel32PatchKind kind;
	uint64_t       targetRva;
	uint32_t       size;
	uint32_t       reserved;
};

// Inline hooks require PluginFlags::NativeHooks. The target is the plugin's
// hook function. Use getInlineHookOriginal after commit succeeds to get the
// function pointer that calls the original code. Set flags and reserved fields
// to zero.
struct InlineHookRequest {
	uint32_t    structSize;
	uint32_t    flags;
	uint64_t    rva;
	const void* expected;
	uint32_t    expectedSize;
	uint32_t    reserved;
	void*       target;
	uintptr_t   reserved2;
};

// A relay jumps to target, which must be committed executable memory, usually
// a function of the plugin. Set flags to zero. Each load of a plugin can use up
// to 256 relay slots. A slot that was written once is never given out again in
// this process, also after rollback or unload, and it counts toward the limit
// until the plugin loads again. Cancel frees a slot that was not written.
struct RelayRequest {
	uint32_t    structSize;
	uint32_t    flags;
	const void* target;
};

struct CommitResult {
	uint32_t        structSize;
	// OriginalStateRestored means that no operation from a failed commit remains
	// active. A successful commit keeps flags at None.
	CommitFlags     flags;
	Result          result;
	FailureReason   failureReason;
	OperationHandle operation;
};

inline constexpr uint32_t BytePatchRequestSize          = static_cast<uint32_t>(sizeof(BytePatchRequest));
inline constexpr uint32_t BytePatchRequestRequiredSize  = BytePatchRequestSize;
inline constexpr uint32_t Rel32PatchRequestSize         = static_cast<uint32_t>(sizeof(Rel32PatchRequest));
inline constexpr uint32_t Rel32PatchRequestRequiredSize = Rel32PatchRequestSize;
inline constexpr uint32_t InlineHookRequestSize         = static_cast<uint32_t>(sizeof(InlineHookRequest));
inline constexpr uint32_t InlineHookRequestRequiredSize = InlineHookRequestSize;
inline constexpr uint32_t RelayRequestSize              = static_cast<uint32_t>(sizeof(RelayRequest));
inline constexpr uint32_t RelayRequestRequiredSize      = RelayRequestSize;
inline constexpr uint32_t CommitResultSize              = static_cast<uint32_t>(sizeof(CommitResult));
inline constexpr uint32_t CommitResultRequiredSize      = CommitResultSize;

using BeginTransactionFn      = Result(__cdecl*)(const PluginContext* context, TransactionHandle* transaction) noexcept;
using StageBytePatchFn        = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const BytePatchRequest* request, OperationHandle* operation) noexcept;
using StageRel32PatchFn       = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const Rel32PatchRequest* request, OperationHandle* operation) noexcept;
using StageInlineHookFn       = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const InlineHookRequest* request, OperationHandle* operation) noexcept;
using CommitFn                = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, CommitResult* result) noexcept;
using GetInlineHookOriginalFn = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, OperationHandle operation, void** original) noexcept;
using CancelTransactionFn     = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction) noexcept;
using StageRelayFn            = Result(__cdecl*)(const PluginContext* context, TransactionHandle transaction, const RelayRequest* request, OperationHandle* operation, uint64_t* relayRva) noexcept;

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
static_assert(sizeof(CommitResult) == 24);

}

struct MutationService {
	static constexpr ServiceId Id         = ServiceId::Mutation;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                           serviceSize;
	uint32_t                           serviceVersion;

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
	Mutations::BeginTransactionFn      beginTransaction;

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
	Mutations::StageBytePatchFn        stageBytePatch;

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
	Mutations::StageRel32PatchFn       stageRel32Patch;

	/// Stages an inline hook. It copies the request and expected bytes without changing game memory.
	///
	/// While the plugin loads, this call must come from the thread that loads the plugin. A call from a different thread
	/// returns Unsupported. After commit succeeds, use getInlineHookOriginal to get a pointer that calls the original code.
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
	Mutations::StageInlineHookFn       stageInlineHook;

	/// Validates and applies all staged operations in a transaction. A transaction can enter commit only once.
	///
	/// While the plugin loads, a commit with a staged inline hook must come from the thread that loads the plugin.
	/// A call from a different thread returns Unsupported in this case.
	///
	/// Check both the return value and the CommitResult. If an operation fails during application, D2RLoader tries to
	/// restore the changes. Rollback can fail. A relay slot keeps its bytes after rollback once D2RLoader starts writing it.
	/// Cancel the failed transaction to release it and retry any cleanup that is still necessary.
	/// @param context The plugin context. It must not be null.
	/// @param transaction A transaction handle from beginTransaction.
	/// @param result A writable pointer that receives the outcome and, when available, the failure reason and operation
	/// handle. Set structSize to CommitResultSize before the call.
	/// @retval Success The transaction committed and all staged operations are active.
	/// @retval Conflict An operation overlaps another operation in this transaction, a committed or partially restored
	/// transaction, or an existing tracked modification.
	/// @retval ExpectedBytesMismatch The bytes at an operation's address do not match its expected bytes.
	/// @retval CommitFailed Hook preparation, a memory write, hook activation, or change tracking failed.
	/// The rollback succeeded.
	/// @retval RollbackFailed D2RLoader could not restore the changes after a commit failure.
	/// @retval Unsupported The transaction has an inline hook and the plugin did not declare PluginFlags::NativeHooks,
	/// or the transaction has an inline hook and the call came from a different thread while the plugin loads.
	/// @retval InvalidArgument context or result is null, structSize is too small, an address is outside D2R.exe,
	/// a patch violates the relay slot rules, or a relative target is out of reach.
	/// @retval NotFound The transaction does not exist or belongs to a different plugin.
	/// @retval InvalidState The transaction is empty or is no longer in the staging state.
	/// @retval OwnerInactive D2RLoader could not acquire access for a loading or active plugin from context.
	/// @retval CallbackFault D2RLoader could not read or write the result. If application succeeded, it attempts to undo it.
	/// @retval Unavailable D2RLoader could not read the current bytes or caught a C++ exception during commit.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Mutations::CommitFn                commit;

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
	/// Cancel frees unwritten relay slots. Successful changes remain until the plugin unloads.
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
	Mutations::CancelTransactionFn     cancelTransaction;

	/// Reserves a 16-byte slot in the .relays section of D2R.exe and returns its RVA at once. The slot jumps to the
	/// requested target after commit writes it.
	///
	/// Check HasMutationServiceField with MutationServiceStageRelayFieldEnd before calling. Use the returned RVA as the
	/// target of a relative patch in the same transaction. Commit writes the slot before the patches that use it.
	/// Only a relay operation can write inside the relay section.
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
	/// @since 0.4.0
	Mutations::StageRelayFn            stageRelay;
};

inline constexpr uint32_t MutationServiceSize               = static_cast<uint32_t>(sizeof(MutationService));
inline constexpr uint32_t MutationServiceRequiredSize       = static_cast<uint32_t>(offsetof(MutationService, cancelTransaction) + sizeof(Mutations::CancelTransactionFn));
inline constexpr uint32_t MutationServiceStageRelayFieldEnd = static_cast<uint32_t>(offsetof(MutationService, stageRelay) + sizeof(Mutations::StageRelayFn));

inline auto HasMutationServiceField(const MutationService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == MutationService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<MutationService> && std::is_trivially_copyable_v<MutationService>);
static_assert(sizeof(MutationService) == 72);
static_assert(MutationServiceRequiredSize == 64);
static_assert(MutationServiceStageRelayFieldEnd == 72);

}
