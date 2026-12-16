#pragma once

#include <cstddef>
#include <cstdint>

namespace D2RL {

struct PluginContext;

namespace Storage {

/// Selects a directory for the plugin or the live game.
/// @origin d2rloader
/// @since 0.6.0
enum class Kind : uint32_t {
	/// Persistent data for this plugin and the current mod.
	PluginData = 1,
	/// Disposable data for this plugin and the current mod.
	Cache = 2,
	/// The game's live save directory. D2RLoader does not create it for this call.
	SaveFolder = 3,
};

/// Gives the result of requesting a directory path.
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// D2RLoader copied the path.
	Success = 0,
	/// An argument is missing or is not supported.
	InvalidArgument = 1,
	/// The output buffer cannot hold the path and its final null character.
	BufferTooSmall = 2,
	/// D2RLoader could not resolve or prepare the directory.
	Unavailable = 3,
	/// D2RLoader could not obtain access to a loading or active plugin.
	OwnerInactive = 4,
	/// D2RLoader caught a fault during the call.
	CallbackFault = 5,
};

using GetPathFn = Result(__cdecl*)(const PluginContext* context, Kind kind, wchar_t* buffer, uint32_t capacity, uint32_t* requiredSize) noexcept;

}

namespace Config {

/// Selects the field of Value that holds a setting.
/// @origin d2rloader
/// @since 0.6.0
enum class ValueType : uint32_t {
	/// A TOML boolean.
	Bool = 1,
	/// A signed TOML integer.
	Integer = 2,
	/// A floating-point number. A config read also accepts a TOML integer.
	Number = 3,
	/// A UTF-8 string.
	Text = 4,
};

/// Gives the result of accessing settings or managing a config listener.
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// D2RLoader completed the requested operation.
	Success = 0,
	/// An argument is missing, is not supported, or has an invalid value.
	InvalidArgument = 1,
	/// The requested key or listener does not exist for this plugin.
	NotFound = 2,
	/// The stored value does not match the requested type.
	TypeMismatch = 3,
	/// The text buffer cannot hold the value and its final null character.
	BufferTooSmall = 4,
	/// D2RLoader could not complete the operation in the current state.
	Unavailable = 5,
	/// D2RLoader could not obtain access to a loading or active plugin.
	OwnerInactive = 6,
	/// D2RLoader caught a fault during the call.
	CallbackFault = 7,
};

/// Holds a setting for a typed config call. The plugin supplies this structure and any text buffer.
/// @origin d2rloader
/// @since 0.6.0
struct Value {
	/// Set to at least ValueSize.
	uint32_t structSize;
	/// Set to zero.
	uint32_t reserved0;
	/// The signed value for Integer.
	int64_t integer;
	/// The floating-point value for Number.
	double number;
	/// The value for Bool. Use 0 for false or 1 for true.
	uint32_t boolean;
	/// For a text read, supply the capacity in bytes. Receives the required size including the final null byte.
	/// A text write does not use this field.
	uint32_t textSize;
	/// For a text read, a writable buffer or null to ask for the size. For a write, null-terminated UTF-8 input under 1 MiB.
	char* text;
	/// Set to zero.
	uint64_t reserved;
};

/// Gives the source of a config change.
/// @origin d2rloader
/// @since 0.6.0
enum class ConfigChangedCause : uint32_t {
	/// The plugin wrote its config through the SDK.
	Write = 1,
	/// D2RLoader detected a file change outside the SDK.
	External = 2,
};

/// Describes a change to the plugin's config file. D2RLoader fills the structure.
/// @origin d2rloader
/// @since 0.6.0
struct ConfigChangedEvent {
	/// The number of bytes available in this structure.
	uint32_t structSize;
	/// No flags are defined. D2RLoader sets this field to zero.
	uint32_t flags;
	/// The source of the change.
	ConfigChangedCause cause;
};

/// Receives a config notice on the UI thread in the client or the game thread on a dedicated server.
/// @param context The context of the plugin whose config changed.
/// @param event The notice. The pointer is valid only during this call.
/// @param userData The pointer from the registration, which may be null.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.6.0
using ConfigChangedCallback = void(__cdecl*)(const PluginContext* context, const ConfigChangedEvent* event, void* userData) noexcept;

/// Describes a config listener. The plugin fills the structure before registering it.
/// @origin d2rloader
/// @since 0.6.0
struct ConfigChangedListener {
	/// Set to at least ConfigChangedListenerSize.
	uint32_t structSize;
	/// No flags are defined. Set to zero.
	uint32_t flags;
	/// A higher value runs first. Ties use plugin load order, then registration order.
	int32_t priority;
	/// Set to zero.
	uint32_t reserved;
	/// The function to call. It must not be null.
	ConfigChangedCallback callback;
	/// A pointer to pass to the callback. It may be null.
	void* userData;
};

/// Identifies a registered config listener. Zero does not identify a listener.
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;
inline constexpr uint32_t ValueSize = sizeof(Value);
inline constexpr uint32_t ConfigChangedEventSize = sizeof(ConfigChangedEvent);
inline constexpr uint32_t ConfigChangedListenerSize = sizeof(ConfigChangedListener);

using ReadValueFn = Result(__cdecl*)(const PluginContext* context, const char* key, ValueType type, Value* value) noexcept;
using WriteValueFn = Result(__cdecl*)(const PluginContext* context, const char* key, ValueType type, const Value* value) noexcept;
using RegisterConfigChangedListenerFn = Result(__cdecl*)(const PluginContext* context, const ConfigChangedListener* listener, ListenerHandle* handle) noexcept;
using UnregisterConfigChangedListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using GetLoaderSettingFn = Result(__cdecl*)(const PluginContext* context, const char* key, ValueType type, Value* value) noexcept;

static_assert(ValueSize == 48);
static_assert(ConfigChangedEventSize == 12);
static_assert(ConfigChangedListenerSize == 32);

}
}
