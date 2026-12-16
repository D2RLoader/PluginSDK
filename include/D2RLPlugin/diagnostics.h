#pragma once

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/patching.h>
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
	/// No function record covers the address.
	/// @since 0.6.0
	NotFound        = 6,
};

/// Describes how a byte range relates to the expected bytes and to D2RLoader's records of changes.
/// @origin d2rloader
/// @since 0.2.0
enum class ModificationState : uint32_t {
	/// All compared live bytes match the expected bytes.
	Unchanged        = 0,
	/// In a comparison, a recorded plugin patch or hook overlaps the range. In the lists, the range is a record of
	/// a plugin or of D2RLoader.
	Tracked          = 1,
	/// Live bytes differ from the expected bytes and no recorded change overlaps the range.
	Untracked        = 2,
	/// Live bytes differ, no plugin change overlaps the range, and the range is inside a function that D2RLoader
	/// replaced. Only HookStatus has this value, and only when its structSize is HookStatusSize or more.
	/// @since 0.6.0
	ReplacedByLoader = 3,
	/// Live bytes differ, no plugin change overlaps the range, and D2RLoader patched bytes of the range. Only
	/// HookStatus has this value, and only when its structSize is HookStatusSize or more.
	/// @since 0.6.0
	ChangedByLoader  = 4,
};

/// Identifies the kind of change that D2RLoader records for a range.
/// @origin d2rloader
/// @since 0.2.0
enum class ModificationKind : uint32_t {
	/// D2RLoader reports no recorded change kind for the range.
	Unknown           = 0,
	/// The recorded change is a patch to live bytes.
	BytePatch         = 1,
	/// The recorded change is an inline hook, or a function wrap that changed the bytes of the range.
	InlineHook        = 2,
	/// Recorded changes of more than one kind overlap a changed range in HookStatus.
	Multiple          = 3,
	/// The recorded change is a site hook.
	/// @since 0.6.0
	SiteHook          = 4,
	/// D2RLoader patched the bytes when it built the game image. The owner is "d2rloader".
	/// @since 0.6.0
	LoaderPatch       = 5,
	/// The range is a function that D2RLoader replaced. The owner is "d2rloader".
	/// @since 0.6.0
	LoaderReplacement = 6,
};

/// Describes a function of D2R.exe in a FunctionInfo.
/// @origin d2rloader
/// @since 0.6.0
enum class FunctionFlags : uint32_t {
	/// No flag is set.
	None             = 0,
	/// The function is eligible for a wrap. This does not guarantee that the game calls it.
	Wrappable        = 1U << 0,
	/// D2RLoader changed bytes in the function, including any known secondary fragment, when it built the image.
	HasLoaderPatches = 1U << 1,
};

constexpr auto operator |(FunctionFlags left, FunctionFlags right) noexcept -> FunctionFlags {
	return static_cast<FunctionFlags>(static_cast<uint32_t>(left) | static_cast<uint32_t>(right));
}

constexpr auto HasFlag(FunctionFlags value, FunctionFlags flag) noexcept -> bool {
	return (static_cast<uint32_t>(value) & static_cast<uint32_t>(flag)) != 0;
}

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
///
/// When structSize is HookStatusSize or more, a range that would be Untracked is ReplacedByLoader or
/// ChangedByLoader when D2RLoader is the writer, and D2RLoader fills the fields after ownerPluginId.
/// @origin d2rloader
/// @since 0.2.0
struct HookStatus {
	/// The size of this structure in bytes. Set it to HookStatusSize before calling queryHookStatus.
	uint32_t          structSize;
	/// Status flags. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The comparison state for the whole query, including bytes with no differences.
	ModificationState state;
	/// The kinds of recorded changes that overlap a changed range. It is Unknown for Unchanged or Untracked ranges,
	/// LoaderReplacement for ReplacedByLoader, and LoaderPatch for ChangedByLoader.
	ModificationKind  kind;
	/// The starting byte offset from the game module base, copied from the query.
	uint64_t          rva;
	/// The number of bytes compared, copied from expectedSize in the query.
	uint32_t          size;
	/// For a tracked range, the number of distinct plugin IDs with a recorded change that overlaps the query.
	/// It is zero for each other state.
	uint32_t          ownerCount;
	/// The null-terminated plugin ID if ownerCount is one. Otherwise this is an empty string.
	char              ownerPluginId[64];
	/// The start of the function that contains the first byte of the query, as a byte offset from the game module
	/// base. Zero when no function record covers that byte.
	/// @since 0.6.0
	uint64_t          functionStartRva;
	/// The kind of that function, or FunctionKind::Unknown when no function record covers that byte.
	/// @since 0.6.0
	FunctionKind      functionKind;
	/// Reserved for future use. D2RLoader sets this field to zero.
	/// @since 0.6.0
	uint32_t          reserved;
};

/// Describes the game function that contains an address. D2RLoader fills it after the plugin sets structSize.
///
/// The record comes from the function list of the D2RLoader build and from the exception directory of D2R.exe.
/// A change alone does not identify a function. Use enumerateTrackedModifications for changes in padding or in
/// code without a known function entry.
/// @origin d2rloader
/// @since 0.6.0
struct FunctionInfo {
	/// The size of this structure in bytes. Set it to FunctionInfoSize before calling getFunctionInfo.
	uint32_t      structSize;
	/// Wrappable and HasLoaderPatches, when they apply.
	FunctionFlags flags;
	/// The start of the function, as a byte offset from the game module base.
	uint64_t      startRva;
	/// The known size in bytes in the original game image, or zero if unknown. For bounds from unwind data this
	/// covers the primary fragment only. A query in a secondary fragment can return this same primary record.
	uint32_t      size;
	/// Tells which code runs for the function and what a plugin can do at the old address.
	FunctionKind  kind;
	/// For Native and NativePatched this is the game entry. Calling it can enter a wrap, including your own.
	/// For a replaced or redirected function this is the current target of the D2RCore import slot, or null if
	/// unavailable. Do not read or patch D2RCore code. A call requires the ABI of the game function. To continue
	/// a wrapped call, use the pointer from getFunctionWrapNext instead. Calling activeAddress can cause recursion.
	const void*   activeAddress;
	/// The ordinal of the D2RCore.dll export that runs in place of the function, or zero.
	uint32_t      exportOrdinal;
	/// Zero for a native function. For a replaced or redirected function it starts at 1, and D2RLoader increases
	/// it when the ABI or the documented behavior of the replacement changes.
	uint32_t      revision;
	/// The null-terminated name that D2RLoader has for the function, or an empty string. It is never null and
	/// stays valid until the process ends. It is for logs: the name can change between D2RLoader releases.
	const char*   name;
};

/// Receives one function during forEachReplacedFunction.
/// @param info The function. The pointer is valid only during the call.
/// @param userData The pointer that the plugin gave to forEachReplacedFunction.
/// @return True to continue with the next function, false to stop.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using ReplacedFunctionCallback = bool(__cdecl*)(const FunctionInfo* info, void* userData) noexcept;

/// Identifies the original game file that D2RLoader patched. D2RLoader fills it after the plugin sets structSize.
///
/// The values describe the file before the patches of D2RLoader. They do not change between D2RLoader releases
/// for one game build, so a plugin can compare them with stored values.
/// @origin d2rloader
/// @since 0.6.0
struct GameImageInfo {
	/// The size of this structure in bytes. Set it to GameImageInfoSize before calling getGameImageInfo.
	uint32_t    structSize;
	/// Flags of the image. D2RLoader sets this field to zero.
	uint32_t    flags;
	/// The size of the original game file in bytes.
	uint64_t    originalFileSize;
	/// The TimeDateStamp field of the PE header of the original game file.
	uint32_t    peTimeDateStamp;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t    reserved;
	/// The SHA-256 hash of the original game file.
	uint8_t     sha256[32];
	/// The build version text of PluginContext, for example for a log line. It is never null and stays valid
	/// until the process ends.
	const char* buildVersion;
	/// The build name text of PluginContext. It is never null and stays valid until the process ends.
	const char* buildName;
};

/// Describes one entry that D2RLoader writes when it lists changed ranges or tracked modifications.
///
/// In a comparison, a tracked entry covers the changed bytes that overlap one recorded patch or hook. An untracked
/// entry covers changed bytes with no recorded owner. In the tracked list, each entry covers a whole recorded change.
///
/// A change of D2RLoader is a tracked entry with the owner "d2rloader" and the kind LoaderPatch or
/// LoaderReplacement.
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
	/// Tracked for a recorded change of a plugin or of D2RLoader, or Untracked for changed bytes with no record.
	ModificationState state;
	/// The kind of the recorded change for a tracked entry, or Unknown for an untracked entry.
	ModificationKind  kind;
	/// For an inline hook, whether its recorded address for calling the original code is in executable memory.
	/// It is Unknown for each other kind and for untracked entries.
	CallThroughState  callThrough;
	/// The null-terminated plugin ID for a tracked change of a plugin, "d2rloader" for a change of D2RLoader, or an
	/// empty string for an untracked entry.
	char              ownerPluginId[64];
};

inline constexpr uint32_t HookQuerySize                 = static_cast<uint32_t>(sizeof(HookQuery));
inline constexpr uint32_t HookQueryRequiredSize         = HookQuerySize;
inline constexpr uint32_t HookStatusSize                = static_cast<uint32_t>(sizeof(HookStatus));
inline constexpr uint32_t HookStatusRequiredSize        = static_cast<uint32_t>(offsetof(HookStatus, ownerPluginId) + sizeof(HookStatus::ownerPluginId));
inline constexpr uint32_t ModificationRangeSize         = static_cast<uint32_t>(sizeof(ModificationRange));
inline constexpr uint32_t ModificationRangeRequiredSize = ModificationRangeSize;
inline constexpr uint32_t FunctionInfoSize              = static_cast<uint32_t>(sizeof(FunctionInfo));
inline constexpr uint32_t FunctionInfoRequiredSize      = FunctionInfoSize;
inline constexpr uint32_t GameImageInfoSize             = static_cast<uint32_t>(sizeof(GameImageInfo));
inline constexpr uint32_t GameImageInfoRequiredSize     = GameImageInfoSize;
// The owner that D2RLoader gives for its own changes in a ModificationRange.
inline constexpr char     LoaderOwnerId[]               = "d2rloader";

using QueryHookStatusFn               = Result(__cdecl*)(const PluginContext* context, const HookQuery* query, HookStatus* status) noexcept;
// Call once with ranges set to null and capacity set to zero. count receives the
// required number of entries. BufferTooSmall means the query found entries.
using EnumerateModificationRangesFn   = Result(__cdecl*)(const PluginContext* context, const HookQuery* query, ModificationRange* ranges, uint32_t capacity, uint32_t* count) noexcept;
// Lists every patch, hook, wrap, and site hook that plugins made through
// D2RLoader, and the changes of D2RLoader itself, sorted by RVA and then by the
// order of registration. Each entry is Tracked, with its kind, its callThrough
// state, and its owner. The count rules are the same as for
// EnumerateModificationRangesFn. Bytes that a DLL writes directly are not in
// the list.
using EnumerateTrackedModificationsFn = Result(__cdecl*)(const PluginContext* context, ModificationRange* entries, uint32_t capacity, uint32_t* count) noexcept;
using GetFunctionInfoFn               = Result(__cdecl*)(const PluginContext* context, uint64_t rva, FunctionInfo* info) noexcept;
using ForEachReplacedFunctionFn       = Result(__cdecl*)(const PluginContext* context, ReplacedFunctionCallback callback, void* userData, uint32_t* count) noexcept;
using GetGameImageInfoFn              = Result(__cdecl*)(const PluginContext* context, GameImageInfo* info) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(ModificationState) == sizeof(uint32_t));
static_assert(sizeof(ModificationKind) == sizeof(uint32_t));
static_assert(sizeof(CallThroughState) == sizeof(uint32_t));
static_assert(sizeof(FunctionFlags) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<HookQuery> && std::is_trivially_copyable_v<HookQuery>);
static_assert(std::is_standard_layout_v<HookStatus> && std::is_trivially_copyable_v<HookStatus>);
static_assert(std::is_standard_layout_v<ModificationRange> && std::is_trivially_copyable_v<ModificationRange>);
static_assert(std::is_standard_layout_v<FunctionInfo> && std::is_trivially_copyable_v<FunctionInfo>);
static_assert(std::is_standard_layout_v<GameImageInfo> && std::is_trivially_copyable_v<GameImageInfo>);
static_assert(sizeof(HookQuery) == 32);
static_assert(HookStatusRequiredSize == 96);
static_assert(offsetof(HookStatus, functionStartRva) == 96);
static_assert(offsetof(HookStatus, functionKind) == 104);
static_assert(sizeof(HookStatus) == 112);
static_assert(sizeof(ModificationRange) == 96);
static_assert(sizeof(FunctionInfo) == 48);
static_assert(offsetof(FunctionInfo, activeAddress) == 24);
static_assert(offsetof(FunctionInfo, name) == 40);
static_assert(sizeof(GameImageInfo) == 72);
static_assert(offsetof(GameImageInfo, sha256) == 24);
static_assert(offsetof(GameImageInfo, buildVersion) == 56);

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
	///
	/// With a status of HookStatusSize bytes, a changed range without a plugin change is ReplacedByLoader or
	/// ChangedByLoader when D2RLoader is the writer, and the status names the function of the range.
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
	/// From SDK 0.6.0 the list also has the changes of D2RLoader: changed bytes that D2RLoader patched or replaced,
	/// and that no plugin changed, are tracked entries with the owner LoaderOwnerId ("d2rloader"). Untracked entries
	/// cover changed bytes with no known owner. Entries are sorted by RVA, then size, then plugin ID.
	/// The number of entries has no fixed limit. Get the count first, and do not use an array of a fixed size.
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
	/// Lists all plugin changes that D2RLoader currently tracks, and the changes of D2RLoader itself.
	///
	/// Each entry is Tracked and gives the full range, kind, and owner. Entries are sorted by RVA, then by registration
	/// order for equal RVAs. From SDK 0.6.0 the list also has the changes of D2RLoader, with the owner LoaderOwnerId
	/// ("d2rloader"): one LoaderReplacement entry for each replaced function, and one LoaderPatch entry for each
	/// other run of bytes that D2RLoader changed. The list can have many thousand entries, so get the count first and
	/// do not use an array of a fixed size. Bytes that a DLL writes directly are not in the list.
	/// For an inline hook, callThrough is Yes if its recorded call-through address is executable, and No otherwise.
	/// Each other kind reports Unknown. An executable address alone does not prove a call is safe.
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
	/// Describes the game function that contains an address: its known bounds, kind, and active address.
	///
	/// Use it before a call, a hook, or a patch at a game address, to learn if D2RLoader replaced, redirected, or
	/// patched the function. The function list is fixed. See FunctionInfo for the meaning of activeAddress.
	/// @param context The plugin context. It must not be null.
	/// @param rva An address inside the function, as a byte offset from the game module base.
	/// @param info Receives the function. It must not be null. Set structSize to FunctionInfoSize before the call.
	/// @retval Success info has the function.
	/// @retval NotFound No function record covers rva. This includes padding and edits without a known function entry.
	/// @retval InvalidArgument context or info is null, or structSize is too small.
	/// @retval Unavailable The game image has no valid function list.
	/// @retval OwnerInactive D2RLoader could not take a lease for a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault while it read or wrote info.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Diagnostics::GetFunctionInfoFn               getFunctionInfo;
	/// Visits each known game function that D2RLoader replaced, redirected, or patched, in order of increasing RVA.
	///
	/// The list has the kinds NativePatched, ReplacedCallable, Replaced, and Redirected. It does not change while the
	/// process runs.
	/// @param context The plugin context. It must not be null.
	/// @param callback The function to call for each entry. Pass null to get only the count.
	/// @param userData A plugin pointer that D2RLoader passes unchanged to the callback. It can be null.
	/// @param count Receives the number of functions in the list, also when the callback stops early. It can be null
	/// when callback is not null.
	/// @retval Success D2RLoader set count and called the callback, if any, for each function or until it returned false.
	/// @retval InvalidArgument context is null, or callback and count are both null.
	/// @retval Unavailable The game image has no valid function list.
	/// @retval OwnerInactive D2RLoader could not take a lease for a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault in the callback or while it wrote count.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Diagnostics::ForEachReplacedFunctionFn       forEachReplacedFunction;
	/// Gets the identity of the original game file: its size, its PE time stamp, its SHA-256 hash, and the build ID.
	///
	/// Compare these values in place of a read of the PE header of the patched image or a hash of a file.
	/// @param context The plugin context. It must not be null.
	/// @param info Receives the identity. It must not be null. Set structSize to GameImageInfoSize before the call.
	/// @retval Success info has the identity.
	/// @retval InvalidArgument context or info is null, or structSize is too small.
	/// @retval Unavailable The game image has no function list, so D2RLoader does not know the original file.
	/// @retval OwnerInactive D2RLoader could not take a lease for a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault while it read or wrote info.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Diagnostics::GetGameImageInfoFn              getGameImageInfo;
};

inline constexpr uint32_t DiagnosticsServiceSize         = static_cast<uint32_t>(sizeof(DiagnosticsService));
inline constexpr uint32_t DiagnosticsServiceRequiredSize = 16;
inline constexpr uint32_t DiagnosticsServiceEnumerateModificationRangesFieldEnd
    = static_cast<uint32_t>(offsetof(DiagnosticsService, enumerateModificationRanges) + sizeof(Diagnostics::EnumerateModificationRangesFn));
inline constexpr uint32_t DiagnosticsServiceEnumerateTrackedModificationsFieldEnd
    = static_cast<uint32_t>(offsetof(DiagnosticsService, enumerateTrackedModifications) + sizeof(Diagnostics::EnumerateTrackedModificationsFn));
inline constexpr uint32_t DiagnosticsServiceGetFunctionInfoFieldEnd = static_cast<uint32_t>(offsetof(DiagnosticsService, getFunctionInfo) + sizeof(Diagnostics::GetFunctionInfoFn));
inline constexpr uint32_t DiagnosticsServiceForEachReplacedFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(DiagnosticsService, forEachReplacedFunction) + sizeof(Diagnostics::ForEachReplacedFunctionFn));
inline constexpr uint32_t DiagnosticsServiceGetGameImageInfoFieldEnd = static_cast<uint32_t>(offsetof(DiagnosticsService, getGameImageInfo) + sizeof(Diagnostics::GetGameImageInfoFn));

inline auto HasDiagnosticsServiceField(const DiagnosticsService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == DiagnosticsService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<DiagnosticsService> && std::is_trivially_copyable_v<DiagnosticsService>);
static_assert(offsetof(DiagnosticsService, enumerateModificationRanges) == 16);
static_assert(DiagnosticsServiceEnumerateModificationRangesFieldEnd == 24);
static_assert(offsetof(DiagnosticsService, enumerateTrackedModifications) == 24);
static_assert(DiagnosticsServiceEnumerateTrackedModificationsFieldEnd == 32);
static_assert(DiagnosticsServiceGetFunctionInfoFieldEnd == 40);
static_assert(DiagnosticsServiceForEachReplacedFunctionFieldEnd == 48);
static_assert(DiagnosticsServiceGetGameImageInfoFieldEnd == 56);
static_assert(sizeof(DiagnosticsService) == 56);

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
