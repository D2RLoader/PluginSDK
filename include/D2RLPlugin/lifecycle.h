#pragma once

#include <D2RLPlugin/version.h>
#include <cstddef>
#include <cstdint>

#define D2RL_PLUGIN_GET_INFO_EXPORT "D2RLoaderGetPluginInfo"
#define D2RL_PLUGIN_LOAD_EXPORT     "D2RLoaderLoadPlugin"
#define D2RL_PLUGIN_UNLOAD_EXPORT   "D2RLoaderUnloadPlugin"

namespace D2RL {

/// Declares the plugin's role and optional flags. The plugin sets these values in PluginInfo.
///
/// For ABI 3 or newer, select one of Client, Server, and Shared. You can also set ModScopedOnly, NativeHooks, or both.
/// D2RLoader treats plugins with ABI 2 as Shared and preserves their other flags.
/// @origin d2rloader
/// @since 0.2.0
enum class PluginFlags : uint32_t {
	/// No flags or role bits. ABI 3 and newer require a role, so None is not valid on its own for those ABIs.
	None          = 0,
	/// Restricts the plugin to the active mod's plugin folder. D2RLoader rejects it from the global folder.
	ModScopedOnly = 0x00000001U,
	/// Declares use of native hooks or native item editing. D2RLoader requires this flag for those operations.
	/// D2RLoader calls raw inline replacements directly, so a fault has no plugin callback protection and can stop the game.
	NativeHooks   = 0x00000002U,
	/// Selects the client role for UI, input, and other behavior local to a client.
	Client        = 0x00000004U,
	/// Selects the server role for behavior on the game host, such as gameplay rules.
	Server        = 0x00000008U,
	/// Selects the role for behavior needed on both sides. D2RLoader includes it in the TCP/IP shared plugin comparison.
	Shared        = 0x0000000CU,
};

inline constexpr uint32_t PluginRoleMask  = 0x0000000CU;
inline constexpr uint32_t PluginKnownMask = 0x0000000FU;

/// Identifies the plugin folder that D2RLoader used. D2RLoader sets the load scope in PluginContext.
/// @origin d2rloader
/// @since 0.2.0
enum class LoadScope : uint32_t {
	/// The plugin comes from the active mod's D2RLoader plugin folder.
	Mod    = 1,
	/// The plugin comes from the game's global D2RLoader plugin folder, outside the active mod.
	Global = 2,
};

constexpr auto FlagsValue(PluginFlags flags) noexcept -> uint32_t {
	return static_cast<uint32_t>(flags);
}

constexpr auto operator |(PluginFlags lhs, PluginFlags rhs) noexcept -> PluginFlags {
	return static_cast<PluginFlags>(FlagsValue(lhs) | FlagsValue(rhs));
}

constexpr auto operator &(PluginFlags lhs, PluginFlags rhs) noexcept -> PluginFlags {
	return static_cast<PluginFlags>(FlagsValue(lhs) & FlagsValue(rhs));
}

constexpr auto operator |=(PluginFlags& lhs, PluginFlags rhs) noexcept -> PluginFlags& {
	lhs = lhs | rhs;
	return lhs;
}

constexpr auto HasFlag(PluginFlags flags, PluginFlags flag) noexcept -> bool {
	const uint32_t value = FlagsValue(flag);
	return value != 0 && (FlagsValue(flags) & value) == value;
}

constexpr auto PluginRoleValue(PluginFlags flags) noexcept -> uint32_t {
	return FlagsValue(flags) & PluginRoleMask;
}

constexpr auto NormalizePluginFlagsForAbiVersion(uint32_t abiVersion, PluginFlags flags) noexcept -> PluginFlags {
	if (abiVersion >= D2RL_PLUGIN_ROLES_ABI_VERSION) {
		return flags;
	}

	const uint32_t nonRoleFlags = FlagsValue(flags) & ~PluginRoleMask;
	return static_cast<PluginFlags>(nonRoleFlags | FlagsValue(PluginFlags::Shared));
}

constexpr auto HasValidPluginRole(PluginFlags flags) noexcept -> bool {
	const uint32_t role = PluginRoleValue(flags);
	return role == FlagsValue(PluginFlags::Client) || role == FlagsValue(PluginFlags::Server) || role == FlagsValue(PluginFlags::Shared);
}

constexpr auto HasOnlyKnownPluginFlags(PluginFlags flags) noexcept -> bool {
	return (FlagsValue(flags) & ~PluginKnownMask) == 0;
}

static_assert(PluginRoleValue(NormalizePluginFlagsForAbiVersion(2, PluginFlags::None)) == FlagsValue(PluginFlags::Shared));
static_assert(PluginRoleValue(NormalizePluginFlagsForAbiVersion(3, PluginFlags::None)) == FlagsValue(PluginFlags::None));
static_assert(HasFlag(NormalizePluginFlagsForAbiVersion(2, PluginFlags::NativeHooks), PluginFlags::NativeHooks));
static_assert(HasFlag(PluginFlags::Shared, PluginFlags::Shared));
static_assert(!HasFlag(PluginFlags::Client, PluginFlags::Shared));

/// Describes a plugin to D2RLoader. The plugin fills this structure and returns its address from D2RLoaderGetPluginInfo.
///
/// D2RLoader reads the structure and its null-terminated strings after that call returns and while loading the plugin.
/// Use static storage for the structure and its strings.
/// @origin d2rloader
/// @since 0.2.0
struct PluginInfo {
	/// The size in bytes. Set it to PluginInfoSize. D2RLoader requires at least PluginInfoRequiredSize.
	uint32_t    infoSize;
	/// The plugin ABI version. Set it to D2RL_PLUGIN_ABI_VERSION from the SDK you build with.
	/// D2RLoader rejects versions outside the range it supports.
	uint32_t    abiVersion;
	/// The unique plugin ID, 1 to 127 bytes. Use lowercase ASCII letters, digits, periods, underscores, and hyphens.
	/// Separators cannot be first, last, or adjacent. The ID d2rloader and the prefix d2rloader. are reserved.
	const char* id;
	/// The display name that D2RLoader records for the plugin. It must not be null or empty.
	const char* name;
	/// The plugin version. Prefer SemVer 2.0.0. D2RLoader looks for a valid version of at most 63 bytes in the first
	/// 256 bytes. If the string is null or empty, or has no version that D2RLoader accepts, D2RLoader records the
	/// version as invalid.
	const char* version;
	/// The author name that D2RLoader records for the plugin. It must not be null or empty.
	const char* author;
	/// An optional description D2RLoader can show in its detailed log. It may be null or empty.
	const char* description;
	/// The selected plugin role and any optional PluginFlags. D2RLoader rejects unknown flag bits.
	PluginFlags flags;
	/// Reserved for future use. Set all four entries to zero.
	uint32_t    reserved[4];
};

inline constexpr uint32_t PluginInfoSize            = static_cast<uint32_t>(sizeof(PluginInfo));
inline constexpr uint32_t PluginInfoRequiredSize    = static_cast<uint32_t>(offsetof(PluginInfo, reserved));
inline constexpr uint32_t PluginInfoAbiVersionSize  = static_cast<uint32_t>(offsetof(PluginInfo, abiVersion) + sizeof(uint32_t));
inline constexpr uint32_t PluginInfoDescriptionSize = static_cast<uint32_t>(offsetof(PluginInfo, description) + sizeof(const char*));
inline constexpr uint32_t PluginInfoFlagsSize       = static_cast<uint32_t>(offsetof(PluginInfo, flags) + sizeof(PluginFlags));

inline auto HasPluginInfoField(const PluginInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->infoSize >= fieldEndOffset;
}

}
