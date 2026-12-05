#pragma once

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/services.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Diagnostics {

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unavailable     = 2,
	OwnerInactive   = 3,
	CallbackFault   = 4,
	BufferTooSmall  = 5,
};

enum class ModificationState : uint32_t {
	Unchanged = 0,
	Tracked   = 1,
	Untracked = 2,
};

enum class ModificationKind : uint32_t {
	Unknown    = 0,
	BytePatch  = 1,
	InlineHook = 2,
	Multiple   = 3,
};

enum class CallThroughState : uint32_t {
	Unknown = 0,
	No      = 1,
	Yes     = 2,
};

struct HookQuery {
	uint32_t    structSize;
	uint32_t    flags;
	uint64_t    rva;
	const void* expected;
	uint32_t    expectedSize;
	uint32_t    reserved;
};

// QueryHookStatus compares expectedSize live bytes at rva with expected. A
// changed range is Tracked when it overlaps a D2RLoader-managed plugin patch or
// inline hook. Untracked means the bytes changed without a known owner.
struct HookStatus {
	uint32_t          structSize;
	uint32_t          flags;
	ModificationState state;
	ModificationKind  kind;
	uint64_t          rva;
	uint32_t          size;
	uint32_t          ownerCount;
	char              ownerPluginId[64];
};

// ownerPluginId is filled only when one plugin owns the tracked range.
// ownerCount still reports how many distinct plugin owners overlap it.

// Each tracked entry describes one known patch or hook inside a changed range.
// Untracked entries cover changed bytes with no known owner. callThrough is Yes
// only when D2RLoader can prove that an inline hook has an executable pointer
// for calling the original code.
struct ModificationRange {
	uint32_t          structSize;
	uint32_t          flags;
	uint64_t          rva;
	uint32_t          size;
	ModificationState state;
	ModificationKind  kind;
	CallThroughState  callThrough;
	char              ownerPluginId[64];
};

inline constexpr uint32_t HookQuerySize                 = static_cast<uint32_t>(sizeof(HookQuery));
inline constexpr uint32_t HookQueryRequiredSize         = HookQuerySize;
inline constexpr uint32_t HookStatusSize                = static_cast<uint32_t>(sizeof(HookStatus));
inline constexpr uint32_t HookStatusRequiredSize        = HookStatusSize;
inline constexpr uint32_t ModificationRangeSize         = static_cast<uint32_t>(sizeof(ModificationRange));
inline constexpr uint32_t ModificationRangeRequiredSize = ModificationRangeSize;

using QueryHookStatusFn             = Result(__cdecl*)(const PluginContext* context, const HookQuery* query, HookStatus* status) noexcept;
// Call once with ranges set to null and capacity set to zero. count receives the
// required number of entries. BufferTooSmall means the query found entries.
using EnumerateModificationRangesFn = Result(__cdecl*)(const PluginContext* context, const HookQuery* query, ModificationRange* ranges, uint32_t capacity, uint32_t* count) noexcept;
// Lists every patch and inline hook that plugins made through D2RLoader, sorted
// by RVA and then by the order of registration. Each entry is Tracked, with
// kind BytePatch or InlineHook, its callThrough state, and its owner. The count
// rules are the same as for EnumerateModificationRangesFn. D2RLoader's own
// patches and bytes that a DLL writes directly are not in the list.
using EnumerateTrackedModificationsFn = Result(__cdecl*)(const PluginContext* context, ModificationRange* entries, uint32_t capacity, uint32_t* count) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(ModificationState) == sizeof(uint32_t));
static_assert(sizeof(ModificationKind) == sizeof(uint32_t));
static_assert(sizeof(CallThroughState) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<HookQuery> && std::is_trivially_copyable_v<HookQuery>);
static_assert(std::is_standard_layout_v<HookStatus> && std::is_trivially_copyable_v<HookStatus>);
static_assert(std::is_standard_layout_v<ModificationRange> && std::is_trivially_copyable_v<ModificationRange>);
static_assert(sizeof(HookQuery) == 32);
static_assert(sizeof(HookStatus) == 96);
static_assert(sizeof(ModificationRange) == 96);

}

struct DiagnosticsService {
	static constexpr ServiceId Id         = ServiceId::Diagnostics;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                   serviceSize;
	uint32_t                                   serviceVersion;
	/// Compares live bytes at a game RVA with the expected bytes and reports the status of the whole range.
	///
	/// If the bytes match, the range is Unchanged. If they differ and a plugin patch or hook overlaps any part
	/// of the range, the range is Tracked. Otherwise it is Untracked. For a Tracked range, kind is Multiple
	/// if both a byte patch and an inline hook overlap it. ownerCount counts distinct plugin owners, and
	/// ownerPluginId is set only when there is one owner. Use enumerateModificationRanges for the exact differences.
	/// @param context The plugin context. It must not be null.
	/// @param query The game RVA and expected bytes. It must not be null. Set structSize to HookQuerySize.
	/// Set flags and reserved to zero.
	/// expected must point to expectedSize bytes. expectedSize must be 1 to 65,536 bytes.
	/// @param status Receives the status. It must not be null. Set structSize to HookStatusSize before the call.
	/// @retval Success status has the comparison result.
	/// @retval Unavailable D2RLoader could not resolve or read the range, prepare the comparison, or collect owners.
	/// @retval InvalidArgument context, query, status, or expected is null. A structSize is too small, flags or reserved
	/// is not zero, or expectedSize is outside 1 to 65,536 bytes.
	/// @retval OwnerInactive D2RLoader could not take a lease for a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault while reading query or expected, reading or writing status,
	/// or otherwise processing the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Diagnostics::QueryHookStatusFn             queryHookStatus;
	/// Lists the exact byte ranges that differ from the expected bytes at a game RVA.
	///
	/// Each tracked entry covers the changed bytes that overlap one known plugin patch or hook. Entries can overlap.
	/// Untracked entries cover changed bytes with no known owner. Entries are sorted by RVA, then size, then plugin ID.
	/// For an inline hook, callThrough is Yes if its recorded call-through address is executable, and No otherwise.
	/// Byte patches and untracked changes report Unknown. An executable address alone does not prove a call is safe.
	///
	/// To get the required count, pass null for ranges and zero for capacity. If the count grows between calls, use
	/// the new count from BufferTooSmall to resize the array and try again.
	/// @param context The plugin context. It must not be null.
	/// @param query The game RVA and expected bytes. It must not be null. Set structSize to HookQuerySize.
	/// Set flags and reserved to zero.
	/// expected must point to expectedSize bytes. expectedSize must be 1 to 65,536 bytes.
	/// @param ranges Receives the entries. Pass null to get only the count.
	/// @param capacity The number of entries that fit in ranges. Use zero for a count-only call.
	/// @param count Receives the number of entries on Success or BufferTooSmall. It must not be null.
	/// @retval Success All entries were written, or there were no differences.
	/// @retval BufferTooSmall There are more entries than capacity, or the count-only call found entries.
	/// D2RLoader writes the required count and no entries.
	/// @retval Unavailable D2RLoader could not resolve the range, read the live bytes, or prepare or count the entries.
	/// @retval InvalidArgument context, query, count, or expected is null. query.structSize is too small, flags or
	/// reserved is not zero, or expectedSize is outside 1 to 65,536 bytes. This also applies when entries exist,
	/// ranges is null, and capacity is not zero.
	/// @retval OwnerInactive D2RLoader could not take a lease for a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault while reading query or expected, writing count or ranges,
	/// or otherwise processing the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Diagnostics::EnumerateModificationRangesFn   enumerateModificationRanges;
	/// Lists all plugin patches and inline hooks that D2RLoader currently tracks.
	///
	/// Each entry is Tracked and gives the full range, kind, and owner. Entries are sorted by RVA, then by registration
	/// order for equal RVAs. D2RLoader's own patches and bytes that a DLL writes directly are not in the list.
	/// For an inline hook, callThrough is Yes if its recorded call-through address is executable, and No otherwise.
	/// Byte patches report Unknown. An executable address alone does not prove a call is safe.
	///
	/// To get the required count, pass null for entries and zero for capacity. If the count grows between calls, use
	/// the new count from BufferTooSmall to resize the array and try again.
	/// @param context The plugin context. It must not be null.
	/// @param entries Receives the tracked entries. Pass null to get only the count.
	/// @param capacity The number of entries that fit in entries. Use zero for a count-only call.
	/// @param count Receives the number of entries on Success or BufferTooSmall. It must not be null.
	/// @retval Success All entries were written, or there were no tracked entries.
	/// @retval BufferTooSmall There are more entries than capacity, or tracked entries exist and entries is null with
	/// zero capacity. No entries are written.
	/// @retval Unavailable D2RLoader could not collect the entries, or their count does not fit in uint32_t.
	/// @retval InvalidArgument context or count is null. This also applies when tracked entries exist, entries is null,
	/// and capacity is not zero.
	/// @retval OwnerInactive D2RLoader could not take a lease for a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault, for example when it wrote count or entries.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Diagnostics::EnumerateTrackedModificationsFn enumerateTrackedModifications;
};

inline constexpr uint32_t DiagnosticsServiceSize         = static_cast<uint32_t>(sizeof(DiagnosticsService));
inline constexpr uint32_t DiagnosticsServiceRequiredSize = 16;
inline constexpr uint32_t DiagnosticsServiceEnumerateModificationRangesFieldEnd
    = static_cast<uint32_t>(offsetof(DiagnosticsService, enumerateModificationRanges) + sizeof(Diagnostics::EnumerateModificationRangesFn));
inline constexpr uint32_t DiagnosticsServiceEnumerateTrackedModificationsFieldEnd
    = static_cast<uint32_t>(offsetof(DiagnosticsService, enumerateTrackedModifications) + sizeof(Diagnostics::EnumerateTrackedModificationsFn));

inline auto HasDiagnosticsServiceField(const DiagnosticsService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == DiagnosticsService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<DiagnosticsService> && std::is_trivially_copyable_v<DiagnosticsService>);
static_assert(offsetof(DiagnosticsService, enumerateModificationRanges) == 16);
static_assert(DiagnosticsServiceEnumerateModificationRangesFieldEnd == 24);
static_assert(offsetof(DiagnosticsService, enumerateTrackedModifications) == 24);
static_assert(DiagnosticsServiceEnumerateTrackedModificationsFieldEnd == 32);
static_assert(sizeof(DiagnosticsService) == 32);

namespace Diagnostics {

// CheckExpectedBytesOrCallThrough reads at most this many changed parts.
inline constexpr uint32_t CallThroughCheckCapacity = 16;

inline auto IsCallThroughHook(const ModificationRange& range) noexcept -> bool {
	if (range.state != ModificationState::Tracked || range.kind != ModificationKind::InlineHook) {
		return false;
	}
	return range.callThrough == CallThroughState::Yes;
}

}

// True when the bytes at rva match expected, or when every changed part is a
// D2RLoader-managed inline hook that can call the original code. Then a call
// to the native function at rva still reaches its original behavior. False
// when the diagnostics service is missing, when a part is untracked, a byte
// patch, or a hook without call-through, or when more than
// CallThroughCheckCapacity parts changed.
inline auto CheckExpectedBytesOrCallThrough(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize) noexcept -> bool {
	if (CheckExpectedBytes(ctx, rva, expected, expectedSize)) {
		return true;
	}

	const DiagnosticsService* diagnostics = nullptr;
	if (QueryService(ctx, &diagnostics) != ServiceQueryResult::Success) {
		return false;
	}

	if (!HasDiagnosticsServiceField(diagnostics, DiagnosticsServiceEnumerateModificationRangesFieldEnd)) {
		return false;
	}

	const Diagnostics::EnumerateModificationRangesFn enumerate = diagnostics->enumerateModificationRanges;
	if (enumerate == nullptr) {
		return false;
	}

	using Ranges = std::array<Diagnostics::ModificationRange, Diagnostics::CallThroughCheckCapacity>;
	const Diagnostics::HookQuery query {
		.structSize   = Diagnostics::HookQuerySize,
		.rva          = rva,
		.expected     = expected,
		.expectedSize = expectedSize,
	};
	Ranges   ranges {};
	uint32_t count = 0;
	if (enumerate(ctx, &query, ranges.data(), Diagnostics::CallThroughCheckCapacity, &count) != Diagnostics::Result::Success) {
		return false;
	}

	if (count == 0 || count > Diagnostics::CallThroughCheckCapacity) {
		return false;
	}

	for (uint32_t index = 0; index < count; ++index) {
		if (!Diagnostics::IsCallThroughHook(ranges[index])) {
			return false;
		}
	}
	return true;
}

}
