#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace PluginData {

/// Reports the result of a plugin data call.
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// The call completed.
	Success          = 0,
	/// A required argument is missing, or a key, a size, a scope, or a flag is not valid.
	InvalidArgument  = 1,
	/// The store has no value with this key.
	NotFound         = 2,
	/// The value exists, but the buffer is missing or too small. D2RLoader does not copy part of the value.
	BufferTooSmall   = 3,
	/// The value would make the data of the plugin larger than the limit of its scope.
	LimitReached     = 4,
	/// The scope needs a different thread.
	WrongThread      = 5,
	/// The scope needs the host of the game, and the caller is a client.
	NotAuthoritative = 6,
	/// The player or unit handle does not identify a player or unit of the current game.
	StaleHandle      = 7,
	/// D2RLoader cannot use the store now, for example in a forEachKey visit of the same store, with no game, when it
	/// could not read the data file of the store, or when the host did not get the character data file of a remote character.
	Unavailable      = 8,
	/// D2RLoader could not obtain access for the plugin.
	OwnerInactive    = 9,
	/// D2RLoader caught a fault during the call, for example from an invalid pointer.
	CallbackFault    = 10,
};

/// Selects the store of a value.
/// @origin d2rloader
/// @since 0.6.0
enum class Scope : uint32_t {
	/// One store of the plugin for all characters of the active mod. D2RLoader keeps it in shared.d2rlp in the PluginData folder.
	/// D2RLoader writes the changes at most every 5 seconds, and when the game session ends, when the game closes normally,
	/// and when the plugin is removed. After a crash or a forced stop, the changes of about the last 5 seconds can be lost.
	Shared    = 1,
	/// The data of one character. D2RLoader keeps it in the file <name>.d2rlp next to the save of the character.
	Character = 2,
	/// The data of the current host game. D2RLoader discards it when the game ends.
	Game      = 3,
	/// The data of one unit. D2RLoader discards it when the game removes the unit, and when the game ends.
	Unit      = 4,
};

/// Asks D2RLoader to send a Game or Unit value to the clients of the game. Each value can have at most 1 KiB.
inline constexpr uint32_t SendToClients = 1U << 0;

/// Selects the store and the owner of a value. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct Target {
	/// The size in bytes. Set it to TargetSize.
	uint32_t structSize;
	/// The store of the value.
	Scope    scope;
	/// SendToClients or zero. SendToClients is valid only for Game and Unit, and only in setData.
	uint32_t flags;
	uint32_t reserved;
	/// A PlayerHandle for Character, a UnitHandle for Unit, and zero for Shared and Game.
	uint64_t handle;
};

/// The character data file had a different save checksum than the loaded save, for example after the player restored an older save.
inline constexpr uint32_t CharacterDataSaveMismatch = 1U << 0;
/// The character data file, or the block of this plugin, was damaged. The plugin has empty character data.
inline constexpr uint32_t CharacterDataDamaged      = 1U << 1;
/// The character has no data file.
inline constexpr uint32_t CharacterDataNoFile       = 1U << 2;

/// Tells a plugin that the data of a joining character is ready.
/// @origin d2rloader
/// @since 0.6.0
struct CharacterDataEvent {
	/// The event size in bytes.
	uint32_t     structSize;
	/// CharacterDataSaveMismatch, CharacterDataDamaged, and CharacterDataNoFile.
	uint32_t     flags;
	/// The handle of the joining player for this plugin.
	PlayerHandle player;
	uint64_t     reserved;
};

/// Receives the notice that the data of a joining character is ready.
///
/// D2RLoader calls it before the game restores the saved pets of the character. The game can still refuse the
/// character after the notice. Then the player handle becomes stale.
///
/// When D2RLoader could not read the data file of the character, the notice has the flags 0, as for a normal load. The
/// calls for the Character data of this player then return Unavailable. A later save of the character in the same game
/// reads the file again. When that read succeeds, the data becomes available, and no new notice runs. The next load of
/// the character reads the file again and sends a new notice.
///
/// When the host did not get the character data file of a remote character, the notice also has the flags 0. The
/// Character data of this player stays unavailable in that game. The client keeps its file.
/// @param context The plugin context.
/// @param event The notice. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using CharacterDataCallback = void(__cdecl*)(const PluginContext* context, const CharacterDataEvent* event, void* userData) noexcept;

/// Configures a callback for the character data notice.
/// @origin d2rloader
/// @since 0.6.0
struct CharacterDataListener {
	/// The size in bytes. Set it to CharacterDataListenerSize.
	uint32_t              structSize;
	/// The flags. Set them to zero.
	uint32_t              flags;
	/// Higher priorities run first. Ties follow plugin load order, then registration order.
	int32_t               priority;
	uint32_t              reserved;
	/// The function D2RLoader calls when the data of a joining character is ready.
	CharacterDataCallback callback;
	/// A pointer D2RLoader passes to the callback. It can be null.
	void*                 userData;
};

/// The value was removed.
inline constexpr uint32_t DataChangedRemoved = 1U << 0;

/// Tells a client plugin that a Game or Unit value with SendToClients changed.
/// @origin d2rloader
/// @since 0.6.0
struct DataChangedEvent {
	/// The event size in bytes.
	uint32_t    structSize;
	/// DataChangedRemoved or zero.
	uint32_t    flags;
	/// The scope and the handle of the value, for a getData call in client scope.
	Target      target;
	/// The null-terminated key.
	const char* key;
	/// The null-terminated ID of the plugin that owns the value.
	const char* pluginId;
};

/// Receives the notice that a value that the host sent to this client changed.
/// @param context The plugin context.
/// @param event The notice. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using DataChangedCallback = void(__cdecl*)(const PluginContext* context, const DataChangedEvent* event, void* userData) noexcept;

/// Configures a callback for changes of values that the host sent to this client.
/// @origin d2rloader
/// @since 0.6.0
struct DataChangedListener {
	/// The size in bytes. Set it to DataChangedListenerSize.
	uint32_t            structSize;
	/// The flags. Set them to zero.
	uint32_t            flags;
	/// Higher priorities run first. Ties follow plugin load order, then registration order.
	int32_t             priority;
	uint32_t            reserved;
	/// The function D2RLoader calls when a value changes.
	DataChangedCallback callback;
	/// A pointer D2RLoader passes to the callback. It can be null.
	void*               userData;
};

/// Receives one key of forEachKey. Do not set or remove a value of the same store here.
/// @param context The context of the plugin that called forEachKey.
/// @param key The null-terminated key. It is valid only during this call.
/// @param size The size of the value in bytes.
/// @param userData The pointer that the plugin gave to forEachKey.
/// @return true to visit the next key, false to end the visit. forEachKey then returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using KeyCallback = bool(__cdecl*)(const PluginContext* context, const char* key, uint32_t size, void* userData) noexcept;

/// Identifies a character data listener registration owned by one plugin.
/// @origin d2rloader
/// @since 0.6.0
using CharacterDataListenerHandle = uint64_t;

/// Identifies a data changed listener registration owned by one plugin.
/// @origin d2rloader
/// @since 0.6.0
using DataChangedListenerHandle = uint64_t;

inline constexpr uint32_t TargetSize                = static_cast<uint32_t>(sizeof(Target));
inline constexpr uint32_t CharacterDataEventSize    = static_cast<uint32_t>(sizeof(CharacterDataEvent));
inline constexpr uint32_t CharacterDataListenerSize = static_cast<uint32_t>(sizeof(CharacterDataListener));
inline constexpr uint32_t DataChangedEventSize      = static_cast<uint32_t>(sizeof(DataChangedEvent));
inline constexpr uint32_t DataChangedListenerSize   = static_cast<uint32_t>(sizeof(DataChangedListener));
inline constexpr uint32_t MaxKeySize                = 64;

using SetDataFn                         = Result(__cdecl*)(const PluginContext* context, const Target* target, const char* key, const void* bytes, uint32_t size) noexcept;
using GetDataFn                         = Result(__cdecl*)(const PluginContext* context, const Target* target, const char* key, void* buffer, uint32_t capacity, uint32_t* requiredSize) noexcept;
using RemoveDataFn                      = Result(__cdecl*)(const PluginContext* context, const Target* target, const char* key) noexcept;
using ForEachKeyFn                      = Result(__cdecl*)(const PluginContext* context, const Target* target, KeyCallback callback, void* userData) noexcept;
using RegisterCharacterDataListenerFn   = Result(__cdecl*)(const PluginContext* context, const CharacterDataListener* listener, CharacterDataListenerHandle* handle) noexcept;
using UnregisterCharacterDataListenerFn = Result(__cdecl*)(const PluginContext* context, CharacterDataListenerHandle handle) noexcept;
using RegisterDataChangedListenerFn     = Result(__cdecl*)(const PluginContext* context, const DataChangedListener* listener, DataChangedListenerHandle* handle) noexcept;
using UnregisterDataChangedListenerFn   = Result(__cdecl*)(const PluginContext* context, DataChangedListenerHandle handle) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Scope) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<Target> && std::is_trivially_copyable_v<Target>);
static_assert(sizeof(Target) == 24);
static_assert(offsetof(Target, handle) == 16);
static_assert(sizeof(CharacterDataEvent) == 24);
static_assert(offsetof(CharacterDataEvent, player) == 8);
static_assert(sizeof(CharacterDataListener) == 32);
static_assert(offsetof(CharacterDataListener, callback) == 16);
static_assert(sizeof(DataChangedEvent) == 48);
static_assert(offsetof(DataChangedEvent, target) == 8);
static_assert(offsetof(DataChangedEvent, key) == 32);
static_assert(offsetof(DataChangedEvent, pluginId) == 40);
static_assert(sizeof(DataChangedListener) == 32);

}

/// Stores byte values of a plugin under a key, for one plugin, character, game, or unit.
///
/// A key is 1 to 64 printable ASCII bytes and is case-sensitive. D2RLoader stores each value under the plugin ID of
/// the caller, so a plugin reads and changes only its own values. The size of a value is its key bytes plus its value
/// bytes. Limits for each plugin: Shared 16 MiB in total, Character 1 MiB for each character and 64 KiB for each value,
/// Game 1 MiB, Unit 4 KiB for each unit, and 1 KiB for each value with SendToClients.
struct PluginDataService {
	static constexpr ServiceId Id         = ServiceId::PluginData;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;
	/// Stores a copy of a value under a key. An existing value with the key is replaced.
	///
	/// Shared works on each thread. Character and Game work only on the game thread of the host. Unit works on the game
	/// thread for the host store and on the UI thread for the client store. Each side has its own Unit store. A client
	/// cannot set a value that the host sent with SendToClients.
	/// @param context The plugin context.
	/// @param target The store and its owner.
	/// @param key A null-terminated key of 1 to 64 printable ASCII bytes.
	/// @param bytes The value. It can be null when size is zero.
	/// @param size The size of the value in bytes. Zero stores an empty value.
	/// @retval Success The store has the new value.
	/// @retval InvalidArgument An argument is null, the key is not valid, target has an unknown scope or flag, or bytes is null and size is not zero.
	/// @retval LimitReached The value is larger than the limit of the scope. The store does not change.
	/// @retval WrongThread The scope needs a different thread.
	/// @retval NotAuthoritative The scope needs the host of the game.
	/// @retval StaleHandle The player or unit handle is not valid in the current game.
	/// @retval Unavailable There is no game, a forEachKey visit of the same store runs, D2RLoader could not read the data
	/// file of the Shared or Character store, or the host did not get the character data file of a remote character.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault accessing an argument.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	PluginData::SetDataFn setData;
	/// Copies a value to a buffer.
	///
	/// Pass a null or small buffer and a non-null requiredSize to get the size of the value. A client reads a value
	/// that the host sent with SendToClients with the Game or Unit scope on the UI thread.
	/// @param context The plugin context.
	/// @param target The store and its owner.
	/// @param key A null-terminated key of 1 to 64 printable ASCII bytes.
	/// @param buffer The buffer for the value. It can be null to query the size.
	/// @param capacity The capacity of buffer in bytes.
	/// @param requiredSize Receives the size of the value in bytes. It can be null.
	/// @retval Success buffer has the value.
	/// @retval InvalidArgument An argument is null, the key is not valid, or target has an unknown scope or a flag.
	/// @retval NotFound The store has no value with this key.
	/// @retval BufferTooSmall The value exists, but buffer is null or too small.
	/// @retval WrongThread The scope needs a different thread.
	/// @retval NotAuthoritative The scope needs the host of the game.
	/// @retval StaleHandle The player or unit handle is not valid in the current game.
	/// @retval Unavailable There is no game, D2RLoader could not read the data file of the Shared or Character store, or
	/// the host did not get the character data file of a remote character.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault accessing an argument.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	PluginData::GetDataFn getData;
	/// Removes a value.
	/// @param context The plugin context.
	/// @param target The store and its owner.
	/// @param key A null-terminated key of 1 to 64 printable ASCII bytes.
	/// @retval Success The store has no value with this key now.
	/// @retval InvalidArgument An argument is null, the key is not valid, or target has an unknown scope or a flag.
	/// @retval NotFound The store has no value with this key.
	/// @retval WrongThread The scope needs a different thread.
	/// @retval NotAuthoritative The scope needs the host of the game.
	/// @retval StaleHandle The player or unit handle is not valid in the current game.
	/// @retval Unavailable There is no game, a forEachKey visit of the same store runs, D2RLoader could not read the data
	/// file of the Shared or Character store, or the host did not get the character data file of a remote character.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault accessing an argument.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	PluginData::RemoveDataFn removeData;
	/// Calls a function for each key of the plugin in a store, before the call returns.
	///
	/// The store does not change during the visit. A setData or removeData call on the same store in the callback
	/// returns Unavailable.
	/// @param context The plugin context.
	/// @param target The store and its owner.
	/// @param callback The function to call for each key.
	/// @param userData A pointer D2RLoader passes to the callback. It can be null.
	/// @retval Success The visit ended, also when the callback returned false or the store is empty.
	/// @retval InvalidArgument An argument is null, or target has an unknown scope or a flag.
	/// @retval WrongThread The scope needs a different thread.
	/// @retval NotAuthoritative The scope needs the host of the game.
	/// @retval StaleHandle The player or unit handle is not valid in the current game.
	/// @retval Unavailable There is no game, a visit of the same store runs, D2RLoader could not read the data file of
	/// the Shared or Character store, or the host did not get the character data file of a remote character.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault in the callback or accessing an argument. The visit ends.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	PluginData::ForEachKeyFn forEachKey;
	/// Registers a notice when the data of a joining character is ready. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The callback and its options.
	/// @param handle Receives the registration handle.
	/// @retval Success The listener is registered.
	/// @retval InvalidArgument An argument is null or the listener has invalid fields.
	/// @retval Unavailable D2RLoader could not add the listener.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault accessing an argument.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	PluginData::RegisterCharacterDataListenerFn registerCharacterDataListener;
	/// Removes a character data listener. The call waits for a running callback of the listener on another thread.
	/// @param context The plugin context.
	/// @param handle The registration handle.
	/// @retval Success The listener is removed.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval NotFound The caller does not own a listener with that handle.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval Unavailable D2RLoader caught an exception during removal or while waiting for callbacks.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	PluginData::UnregisterCharacterDataListenerFn unregisterCharacterDataListener;
	/// Registers a notice when a value that the host sent to this client changes. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The callback and its options.
	/// @param handle Receives the registration handle.
	/// @retval Success The listener is registered.
	/// @retval InvalidArgument An argument is null or the listener has invalid fields.
	/// @retval Unavailable D2RLoader could not add the listener.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault accessing an argument.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	PluginData::RegisterDataChangedListenerFn registerDataChangedListener;
	/// Removes a data changed listener. The call waits for a running callback of the listener on another thread.
	/// @param context The plugin context.
	/// @param handle The registration handle.
	/// @retval Success The listener is removed.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval NotFound The caller does not own a listener with that handle.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval Unavailable D2RLoader caught an exception during removal or while waiting for callbacks.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	PluginData::UnregisterDataChangedListenerFn unregisterDataChangedListener;
};

inline constexpr uint32_t PluginDataServiceSize                                 = static_cast<uint32_t>(sizeof(PluginDataService));
inline constexpr uint32_t PluginDataServiceRequiredSize                         = PluginDataServiceSize;
inline constexpr uint32_t PluginDataServiceSetDataFieldEnd                      = static_cast<uint32_t>(offsetof(PluginDataService, setData) + sizeof(PluginData::SetDataFn));
inline constexpr uint32_t PluginDataServiceGetDataFieldEnd                      = static_cast<uint32_t>(offsetof(PluginDataService, getData) + sizeof(PluginData::GetDataFn));
inline constexpr uint32_t PluginDataServiceRemoveDataFieldEnd                   = static_cast<uint32_t>(offsetof(PluginDataService, removeData) + sizeof(PluginData::RemoveDataFn));
inline constexpr uint32_t PluginDataServiceForEachKeyFieldEnd                   = static_cast<uint32_t>(offsetof(PluginDataService, forEachKey) + sizeof(PluginData::ForEachKeyFn));
inline constexpr uint32_t PluginDataServiceRegisterCharacterDataListenerFieldEnd = static_cast<uint32_t>(offsetof(PluginDataService, registerCharacterDataListener) + sizeof(PluginData::RegisterCharacterDataListenerFn));
inline constexpr uint32_t PluginDataServiceUnregisterCharacterDataListenerFieldEnd = static_cast<uint32_t>(offsetof(PluginDataService, unregisterCharacterDataListener) + sizeof(PluginData::UnregisterCharacterDataListenerFn));
inline constexpr uint32_t PluginDataServiceRegisterDataChangedListenerFieldEnd   = static_cast<uint32_t>(offsetof(PluginDataService, registerDataChangedListener) + sizeof(PluginData::RegisterDataChangedListenerFn));
inline constexpr uint32_t PluginDataServiceUnregisterDataChangedListenerFieldEnd = static_cast<uint32_t>(offsetof(PluginDataService, unregisterDataChangedListener) + sizeof(PluginData::UnregisterDataChangedListenerFn));

inline auto HasPluginDataServiceField(const PluginDataService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == PluginDataService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<PluginDataService> && std::is_trivially_copyable_v<PluginDataService>);
static_assert(offsetof(PluginDataService, setData) == 8);
static_assert(offsetof(PluginDataService, getData) == 16);
static_assert(offsetof(PluginDataService, removeData) == 24);
static_assert(offsetof(PluginDataService, forEachKey) == 32);
static_assert(offsetof(PluginDataService, registerCharacterDataListener) == 40);
static_assert(offsetof(PluginDataService, unregisterCharacterDataListener) == 48);
static_assert(offsetof(PluginDataService, registerDataChangedListener) == 56);
static_assert(offsetof(PluginDataService, unregisterDataChangedListener) == 64);
static_assert(sizeof(PluginDataService) == 72);

}
