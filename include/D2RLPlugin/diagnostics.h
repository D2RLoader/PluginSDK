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

/// Reports the result of a DiagnosticsService operation.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader wrote the comparison status or completed the enumeration. The enumeration can have no entries.
	Success         = 0,
	/// A required argument is missing or a query, output size, or array capacity failed validation.
	InvalidArgument = 1,
	/// D2RLoader could not read the live bytes or prepare the comparison or enumeration result.
	Unavailable     = 2,
	/// D2RLoader could not obtain access to a loading or active plugin.
	OwnerInactive   = 3,
	/// D2RLoader caught a fault during the call, for example while reading expected bytes or writing output.
	CallbackFault   = 4,
	/// The output array cannot hold all entries, or a count-only call found entries.
	/// D2RLoader writes the required count but no entries.
	/// @since 0.3.0
	BufferTooSmall  = 5,
};

/// Describes how a byte range relates to the expected bytes and to D2RLoader's records of plugin changes.
/// @origin d2rloader
/// @since 0.2.0
enum class ModificationState : uint32_t {
	/// All compared live bytes match the expected bytes.
	Unchanged = 0,
	/// In a comparison, a recorded plugin patch or hook overlaps the range. In the tracked list, the range is a record.
	Tracked   = 1,
	/// Live bytes differ from the expected bytes and no recorded plugin patch or hook overlaps the range.
	Untracked = 2,
};

/// Identifies the kind of plugin change that D2RLoader records for a range.
/// @origin d2rloader
/// @since 0.2.0
enum class ModificationKind : uint32_t {
	/// D2RLoader reports no recorded change kind for the range.
	Unknown    = 0,
	/// The recorded change is a patch to live bytes.
	BytePatch  = 1,
	/// The recorded change is an inline hook.
	InlineHook = 2,
	/// Both a recorded byte patch and a recorded inline hook overlap a changed range in HookStatus.
	Multiple   = 3,
};

/// Reports whether the address that a recorded inline hook uses to call the original code is in executable memory.
///
/// This check does not call the address or prove that a call to it is safe.
/// @origin d2rloader
/// @since 0.3.0
enum class CallThroughState : uint32_t {
	/// There is no recorded inline hook to check, such as for a byte patch or an untracked change.
	Unknown = 0,
	/// The recorded inline hook has no call-through address or its address fails the executable-memory check.
	No      = 1,
	/// The recorded inline hook has a call-through address that passes the executable-memory check.
	Yes     = 2,
};

/// Selects the game bytes to compare. The calling plugin supplies the address and the expected bytes.
/// @origin d2rloader
/// @since 0.2.0
struct HookQuery {
	/// The size of this structure in bytes. Set it to HookQuerySize.
	uint32_t    structSize;
	/// Query flags. Set this field to zero.
	uint32_t    flags;
	/// The address of the first byte to compare, as a byte offset from the game module base.
	uint64_t    rva;
	/// The expected bytes for the whole range. Supply a non-null pointer to expectedSize readable bytes.
	const void* expected;
	/// The number of bytes to compare. Supply 1 to 65,536 bytes.
	uint32_t    expectedSize;
	/// Reserved for future use. Set this field to zero.
	uint32_t    reserved;
};

/// Holds the comparison result for a whole HookQuery range. D2RLoader fills it after the plugin sets structSize.
///
/// queryHookStatus compares expectedSize live bytes at the query's rva with expected. If any byte differs, the range
/// is Tracked when a recorded plugin patch or inline hook overlaps any part of it. Otherwise it is Untracked.
/// @origin d2rloader
/// @since 0.2.0
struct HookStatus {
	/// The size of this structure in bytes. Set it to HookStatusSize before calling queryHookStatus.
	uint32_t          structSize;
	/// Status flags. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The comparison state for the whole query, including bytes with no differences.
	ModificationState state;
	/// The kinds of recorded changes that overlap a changed range. It is Unknown for Unchanged or Untracked ranges.
	ModificationKind  kind;
	/// The starting byte offset from the game module base, copied from the query.
	uint64_t          rva;
	/// The number of bytes compared, copied from expectedSize in the query.
	uint32_t          size;
	/// For a tracked range, the number of distinct plugin IDs with a recorded change that overlaps the query.
	/// It is zero for an unchanged or untracked range.
	uint32_t          ownerCount;
	/// The null-terminated plugin ID if ownerCount is one. Otherwise this is an empty string.
	char              ownerPluginId[64];
};

/// Describes one entry that D2RLoader writes when it lists changed ranges or tracked modifications.
///
/// In a comparison, a tracked entry covers the changed bytes that overlap one recorded patch or hook. An untracked
/// entry covers changed bytes with no recorded owner. In the tracked list, each entry covers a whole recorded change.
/// @origin d2rloader
/// @since 0.3.0
struct ModificationRange {
	/// The size of this structure in bytes. D2RLoader sets it to ModificationRangeSize.
	uint32_t          structSize;
	/// Flags for this range. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The first byte of the entry, as a byte offset from the game module base.
	uint64_t          rva;
	/// The number of bytes that this entry covers.
	uint32_t          size;
	/// Whether this entry covers a recorded plugin change or changed bytes with no record.
	ModificationState state;
	/// BytePatch or InlineHook for a tracked entry, or Unknown for an untracked entry.
	ModificationKind  kind;
	/// For an inline hook, whether its recorded address for calling the original code is in executable memory.
	/// It is Unknown for byte patches and untracked entries.
	CallThroughState  callThrough;
	/// The null-terminated plugin ID for a tracked change, or an empty string for an untracked entry.
	char              ownerPluginId[64];
};

inline constexpr uint32_t HookQuerySize                 = static_cast<uint32_t>(sizeof(HookQuery));
inline constexpr uint32_t HookQueryRequiredSize         = HookQuerySize;
inline constexpr uint32_t HookStatusSize                = static_cast<uint32_t>(sizeof(HookStatus));
inline constexpr uint32_t HookStatusRequiredSize        = HookStatusSize;
inline constexpr uint32_t ModificationRangeSize         = static_cast<uint32_t>(sizeof(ModificationRange));
inline constexpr uint32_t ModificationRangeRequiredSize = ModificationRangeSize;

using QueryHookStatusFn               = Result(__cdecl*)(const PluginContext* context, const HookQuery* query, HookStatus* status) noexcept;
// Call once with ranges set to null and capacity set to zero. count receives the
// required number of entries. BufferTooSmall means the query found entries.
using EnumerateModificationRangesFn   = Result(__cdecl*)(const PluginContext* context, const HookQuery* query, ModificationRange* ranges, uint32_t capacity, uint32_t* count) noexcept;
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

	uint32_t                                     serviceSize;
	uint32_t                                     serviceVersion;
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
	Diagnostics::QueryHookStatusFn               queryHookStatus;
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
	/// @since 0.5.0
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

	/// The fixed-size array that CheckExpectedBytesOrCallThrough uses to receive up to CallThroughCheckCapacity entries.
	/// @origin d2rloader
	/// @since 0.5.0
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
