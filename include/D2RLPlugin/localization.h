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
	/// The operation requires a different thread.
	/// @since 0.6.0
	WrongThread = 7,
	/// The active table reference pool has no ID available for the key.
	/// @since 0.6.0
	LimitReached = 8,
};

/// Describes the effective text language of the published string catalog. D2RLoader fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct LanguageInfo {
	/// The size in bytes. Set it to LanguageInfoSize.
	uint32_t structSize;
	/// D2RLoader sets these flags to zero.
	uint32_t flags;
	/// The game's effective text language index.
	int32_t languageIndex;
	/// The null-terminated language code, for example enUS.
	char code[8];
	uint32_t reserved;
};

/// Describes a change to the effective text language after the new catalog is published.
/// @origin d2rloader
/// @since 0.6.0
struct LanguageChangedEvent {
	/// The event size in bytes.
	uint32_t structSize;
	/// D2RLoader sets these flags to zero.
	uint32_t flags;
	/// The game's previous effective text language index.
	int32_t previousIndex;
	/// The game's new effective text language index.
	int32_t currentIndex;
	/// The previous null-terminated language code.
	char previousCode[8];
	/// The new null-terminated language code.
	char currentCode[8];
};

/// Receives a notice on the UI thread after a catalog changes language.
/// @param context The plugin context.
/// @param event The notice. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using LanguageChangedCallback = void(__cdecl*)(const PluginContext* context, const LanguageChangedEvent* event, void* userData) noexcept;

/// Configures a callback for changes to the effective text language.
/// @origin d2rloader
/// @since 0.6.0
struct LanguageListener {
	/// The size in bytes. Set it to LanguageListenerSize.
	uint32_t structSize;
	/// The flags. Set them to zero.
	uint32_t flags;
	/// Higher priorities run first. Ties follow plugin load order, then registration order.
	int32_t priority;
	uint32_t reserved;
	/// The function D2RLoader calls when the published text language changes.
	LanguageChangedCallback callback;
	/// A pointer D2RLoader passes to the callback. It can be null.
	void* userData;
};

/// Identifies a language listener registration owned by one plugin.
/// @origin d2rloader
/// @since 0.6.0
using LanguageListenerHandle = uint64_t;

inline constexpr uint32_t LanguageInfoSize = sizeof(LanguageInfo);
inline constexpr uint32_t LanguageChangedEventSize = sizeof(LanguageChangedEvent);
inline constexpr uint32_t LanguageListenerSize = sizeof(LanguageListener);

using GetStringByIdFn  = Result(__cdecl*)(const PluginContext* context, uint32_t stringId, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using GetStringByKeyFn = Result(__cdecl*)(const PluginContext* context, const char* key, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using GetStringIdFn = Result(__cdecl*)(const PluginContext* context, const char* key, uint16_t* id) noexcept;
using GetLanguageFn = Result(__cdecl*)(const PluginContext* context, LanguageInfo* info) noexcept;
using RegisterLanguageListenerFn = Result(__cdecl*)(const PluginContext* context, const LanguageListener* listener, LanguageListenerHandle* handle) noexcept;
using UnregisterLanguageListenerFn = Result(__cdecl*)(const PluginContext* context, LanguageListenerHandle handle) noexcept;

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
	/// Package JSON defines strings by key, and custom id fields do not create numeric IDs.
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
	/// An unqualified key such as Title uses the namespace named by PluginInfo.id. Use d2r:strCancel for game text or
	/// d2rloader:D2RLoaderSettingsGeneral for loader text. When forceConsole is set and the controller platform has a
	/// suffix, the lookup tries that variant first and uses the original key if the variant has no entry.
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
	/// Gets the game string reference for a localization key. The game's hooked numeric lookup accepts this reference.
	/// An unqualified key uses the plugin's namespace. Custom IDs can change when the data tables reload.
	/// @param context The plugin context.
	/// @param key A null-terminated key of 1 to 1,023 bytes, excluding the trailing null byte.
	/// @param id Receives the game reference. Custom references use IDs 1 to 65,534.
	/// @retval Success id contains the string reference.
	/// @retval NotFound The active catalog has no matching key.
	/// @retval LimitReached The table reference pool cannot assign an ID for the key.
	/// @retval InvalidArgument An argument is null, or the key is empty or longer than 1,023 bytes.
	/// @retval Unavailable No catalog is published, or D2RLoader could not complete the lookup.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault reading the key or writing the output.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Localization::GetStringIdFn getStringId;
	/// Gets the effective text language of the published string catalog.
	/// @param context The plugin context.
	/// @param info Receives the language. Set structSize to LanguageInfoSize.
	/// @retval Success info contains the language.
	/// @retval InvalidArgument An argument is null or structSize is too small.
	/// @retval Unavailable No string catalog is published.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault accessing the output.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Localization::GetLanguageFn getLanguage;
	/// Registers a notice after a text language change. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The callback and its options.
	/// @param handle Receives the registration handle.
	/// @retval Success The listener is registered.
	/// @retval InvalidArgument An argument is null or the listener has invalid fields.
	/// @retval Unavailable D2RLoader could not add a listener, or there is no client UI.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval WrongThread The caller is not on the UI thread or the client startup thread.
	/// @retval CallbackFault D2RLoader caught a fault accessing an argument.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Localization::RegisterLanguageListenerFn registerLanguageListener;
	/// Removes a text language listener.
	/// @param context The plugin context.
	/// @param handle The registration handle.
	/// @retval Success The listener is removed.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval NotFound The caller does not own a listener with that handle.
	/// @retval Unavailable D2RLoader could not remove the listener, or there is no client UI.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval WrongThread The caller is not on the UI thread or the client startup thread.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Localization::UnregisterLanguageListenerFn unregisterLanguageListener;
};

inline constexpr uint32_t LocalizationServiceSize         = static_cast<uint32_t>(sizeof(LocalizationService));
inline constexpr uint32_t LocalizationServiceRequiredSize = offsetof(LocalizationService, getStringByKey) + sizeof(Localization::GetStringByKeyFn);
inline constexpr uint32_t LocalizationServiceGetStringIdFieldEnd = offsetof(LocalizationService, getStringId) + sizeof(Localization::GetStringIdFn);
inline constexpr uint32_t LocalizationServiceGetLanguageFieldEnd = offsetof(LocalizationService, getLanguage) + sizeof(Localization::GetLanguageFn);
inline constexpr uint32_t LocalizationServiceRegisterLanguageListenerFieldEnd = offsetof(LocalizationService, registerLanguageListener) + sizeof(Localization::RegisterLanguageListenerFn);
inline constexpr uint32_t LocalizationServiceUnregisterLanguageListenerFieldEnd = offsetof(LocalizationService, unregisterLanguageListener) + sizeof(Localization::UnregisterLanguageListenerFn);

inline auto HasLocalizationServiceField(const LocalizationService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == LocalizationService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<LocalizationService> && std::is_trivially_copyable_v<LocalizationService>);
static_assert(LocalizationServiceRequiredSize == 24);
static_assert(offsetof(LocalizationService, getStringId) == 24);
static_assert(offsetof(LocalizationService, getLanguage) == 32);
static_assert(offsetof(LocalizationService, registerLanguageListener) == 40);
static_assert(offsetof(LocalizationService, unregisterLanguageListener) == 48);
static_assert(sizeof(LocalizationService) == 56);

}
