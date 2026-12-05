#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Localization {

/// Reports the result of looking up and copying localized text.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader copied the UTF-8 text and its trailing null byte to the output buffer.
	Success         = 0,
	/// A required argument is missing, or the key or numeric ID is outside the accepted range.
	InvalidArgument = 1,
	/// D2RLoader could not prepare the namespace, or the text is at least 1 MiB before its trailing null byte.
	Unavailable     = 2,
	/// The lookup found no active text for the requested key or ID.
	NotFound        = 3,
	/// The text exists, but the output buffer is missing or too small. D2RLoader does not copy partial text.
	BufferTooSmall  = 4,
	/// D2RLoader could not obtain access for the plugin.
	OwnerInactive   = 5,
	/// D2RLoader caught a fault during lookup or copying, for example from an invalid pointer.
	CallbackFault   = 6,
};

using GetStringByIdFn  = Result(__cdecl*)(const PluginContext* context, uint32_t stringId, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using GetStringByKeyFn = Result(__cdecl*)(const PluginContext* context, const char* key, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;

// Text is copied as UTF-8, including the trailing null byte. Pass a null or small
// buffer first to receive BufferTooSmall and the required byte count.
// Local keys search the namespace named by PluginInfo.id, without an added prefix.
// Use d2r:Key or d2rloader:Key for game or loader text.
// Numeric lookup accepts original game IDs only.
// Package JSON defines strings by Key; custom id fields are ignored.

static_assert(sizeof(Result) == sizeof(uint32_t));

}

struct LocalizationService {
	static constexpr ServiceId Id         = ServiceId::Localization;
	static constexpr uint32_t  AbiVersion = 2;

	uint32_t                       serviceSize;
	uint32_t                       serviceVersion;
	/// Copies the active UTF-8 text for an original game string ID.
	///
	/// Package JSON defines strings by key. Custom id fields do not create numeric IDs.
	/// Pass a null or small output buffer and a non-null requiredSize to get the required byte count.
	/// @param context The plugin context.
	/// @param stringId The original game string ID, from 0 to 65,535.
	/// @param output The buffer for the UTF-8 text. It can be null to query the required size.
	/// @param outputSize The capacity of output in bytes.
	/// @param requiredSize Receives the required byte count, including the trailing null byte. It can be null.
	/// @retval Success output has the text and its trailing null byte.
	/// @retval NotFound The active table has no text for this ID, or no table is loaded.
	/// @retval BufferTooSmall The text exists, but output is null or too small. The call does not copy partial text.
	/// @retval InvalidArgument context is null, or stringId is greater than 65,535.
	/// @retval Unavailable The text is 1 MiB or longer, excluding the trailing null byte.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from an invalid output pointer.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Localization::GetStringByIdFn  getStringById;
	/// Copies the active UTF-8 text for a localization key.
	///
	/// An unqualified key such as Title uses the namespace named by PluginInfo.id.
	/// Use d2r:strCancel for game text or d2rloader:D2RLoaderSettingsGeneral for loader text.
	/// When forceConsole is set and the controller platform has a suffix, the lookup tries that variant first.
	/// It uses the original key if there is no entry for the variant.
	/// Pass a null or small output buffer and a non-null requiredSize to get the required byte count.
	/// @param context The plugin context.
	/// @param key A null-terminated key of 1 to 1,023 bytes, excluding the trailing null byte.
	/// @param output The buffer for the UTF-8 text. It can be null to query the required size.
	/// @param outputSize The capacity of output in bytes.
	/// @param requiredSize Receives the required byte count, including the trailing null byte. It can be null.
	/// @retval Success output has the text and its trailing null byte.
	/// @retval NotFound The lookup did not produce text for this key, for example if no table is loaded.
	/// @retval BufferTooSmall The text exists, but output is null or too small. The call does not copy partial text.
	/// @retval InvalidArgument context or key is null, or key is empty or longer than 1,023 bytes.
	/// @retval Unavailable The text is at least 1 MiB before its null byte, or D2RLoader could not prepare the namespace.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from an invalid key or output pointer.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Localization::GetStringByKeyFn getStringByKey;
};

inline constexpr uint32_t LocalizationServiceSize         = static_cast<uint32_t>(sizeof(LocalizationService));
inline constexpr uint32_t LocalizationServiceRequiredSize = LocalizationServiceSize;

inline auto HasLocalizationServiceField(const LocalizationService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == LocalizationService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<LocalizationService> && std::is_trivially_copyable_v<LocalizationService>);
static_assert(sizeof(LocalizationService) == 24);

}
