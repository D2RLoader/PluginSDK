#pragma once

#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL::Sounds {

/// Reports the outcome of a SoundService call.
/// @side shared
/// @thread any
/// @when any
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// D2RLoader completed the operation.
	Success          = 0,
	/// An argument is missing or invalid.
	InvalidArgument  = 1,
	/// D2RLoader could not complete the operation in the current state.
	Unavailable      = 2,
	/// The caller is on the wrong thread for this operation.
	WrongThread      = 3,
	/// This process does not host a running game.
	NotAuthoritative = 4,
	/// D2RLoader could not find the requested sound, unit, instance, or registration.
	NotFound         = 5,
	/// D2RLoader does not recognize the plugin or does not permit this call in its current phase.
	OwnerInactive    = 6,
	/// D2RLoader caught a fault while processing the call.
	CallbackFault    = 7,
	/// This plugin reached its listener limit.
	LimitReached     = 8,
	/// The unit already has a sound queued in this server tick.
	Busy             = 9,
};

/// Selects how playSound finds a sound.
/// @side client
/// @thread ui
/// @when any
/// @origin d2rloader
/// @since 0.6.0
enum class SoundKind : uint32_t {
	/// Select a Sounds.txt row by its row number.
	Row        = 0,
	/// Select a Sounds.txt row by its Sound column.
	Name       = 1,
	/// Select a voice line of the local player's class.
	ClassVoice = 2,
};

/// Selects a voice line of the local player's class. These values are SDK values, not unit events.
/// @side client
/// @thread ui
/// @when any
/// @origin d2rloader
/// @since 0.6.0
enum class ClassVoice : uint32_t {
	/// The player cannot do this.
	Impossible = 0,
	/// The player cannot use this yet.
	CantUseYet = 1,
	/// The player needs more mana.
	NeedMana   = 2,
	/// The player needs a key.
	NeedKey    = 3,
	/// The player cannot carry this.
	CantCarry  = 4,
	/// The player cannot do this in town.
	NotInTown  = 5,
};

/// Describes a local sound to play. The plugin fills the request.
/// @side client
/// @thread ui
/// @when any
/// @origin d2rloader
/// @since 0.6.0
struct SoundRequest {
	/// The size of this structure in bytes. Set it to SoundRequestSize.
	uint32_t    structSize;
	/// The way to select the sound.
	SoundKind   kind;
	/// For Row, the Sounds.txt row number. D2RLoader ignores this field for other kinds.
	uint32_t    soundId;
	/// For ClassVoice, the line to play. D2RLoader ignores this field for other kinds.
	ClassVoice  voice;
	/// For Name, a nonempty, null-terminated Sounds.txt Sound name. Keep it valid until playSound returns.
	const char* name;
	/// The client unit at which to play a row or name. Use InvalidUnitHandle to play it without a position.
	/// A class voice comes from the local player.
	UnitHandle  source;
	/// The volume factor from 0.0 to 1.0. D2RLoader rounds it to 0 through 255. Use 1.0 for the stock volume.
	float       volume;
	/// Reserved. Set it to zero.
	uint32_t    reserved;
};

/// Identifies a sound instance. InvalidSoundInstance means there is no instance.
/// @side client
/// @thread ui
/// @when any
/// @origin d2rloader
/// @since 0.6.0
using SoundInstance = uint64_t;

/// Identifies a sound listener registered by this plugin. InvalidHandle means there is no listener.
/// @side client
/// @thread any
/// @when any
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle = uint64_t;

/// Selects whether the game can start the sound.
/// @side client
/// @thread owner
/// @when active
/// @origin d2rloader
/// @since 0.6.0
enum class SoundDecision : uint32_t {
	/// Allow the next listener or the game to handle the sound.
	Native = 0,
	/// Stop dispatch and prevent the game from starting this sound.
	Mute   = 1,
};

/// Describes a sound before the game starts it. D2RLoader fills the event.
/// @side client
/// @thread owner
/// @when active
/// @origin d2rloader
/// @since 0.6.0
struct SoundEvent {
	/// The size of this event in bytes.
	uint32_t      structSize;
	/// The Sounds.txt row that the game receives.
	uint32_t      soundId;
	/// The source unit, or InvalidUnitHandle when there is no source unit.
	UnitHandle    source;
	/// Set to Mute to prevent this sound from starting. The first Mute ends dispatch.
	SoundDecision decision;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t      reserved;
};

/// Runs on the thread that starts the sound, before the game starts it. Return quickly because sounds can start often.
///
/// Change only decision. Mute does not stop sounds that already play. If the callback faults, its changes are ignored.
/// @param context The context of the plugin that registered the listener.
/// @param event The sound event. It is valid only during the call.
/// @param userData The value that the plugin gave to registerSoundListener. It can be null.
/// @side client
/// @thread owner
/// @when active
/// @origin d2rloader
/// @since 0.6.0
using SoundCallback = void(__cdecl*)(const PluginContext* context, SoundEvent* event, void* userData) noexcept;

/// Describes a listener for sounds that the game, D2RLoader, or a plugin starts. The plugin fills the descriptor.
/// @side client
/// @thread any
/// @when any
/// @origin d2rloader
/// @since 0.6.0
struct SoundListener {
	/// The size of this structure in bytes. Set it to SoundListenerSize.
	uint32_t      structSize;
	/// Flags. Set this field to zero.
	uint32_t      flags;
	/// Higher values run first. Ties use plugin load order, then registration order.
	int32_t       priority;
	/// Reserved. Set it to zero.
	uint32_t      reserved;
	/// The callback to run. It cannot be null.
	SoundCallback callback;
	/// The value to pass to callback unchanged. It can be null.
	void*         userData;
};

inline constexpr SoundInstance  InvalidSoundInstance = 0;
inline constexpr ListenerHandle InvalidHandle        = 0;
inline constexpr uint32_t       SoundRequestSize     = static_cast<uint32_t>(sizeof(SoundRequest));
inline constexpr uint32_t       SoundEventSize       = static_cast<uint32_t>(sizeof(SoundEvent));
inline constexpr uint32_t       SoundListenerSize    = static_cast<uint32_t>(sizeof(SoundListener));

using PlaySoundFn               = Result(__cdecl*)(const PluginContext* context, const SoundRequest* request, SoundInstance* instance) noexcept;
using SetSoundVolumeFn          = Result(__cdecl*)(const PluginContext* context, SoundInstance instance, float volume) noexcept;
using StopSoundFn               = Result(__cdecl*)(const PluginContext* context, SoundInstance instance) noexcept;
using PlayUnitSoundFn           = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t unitEvent) noexcept;
using RegisterSoundListenerFn   = Result(__cdecl*)(const PluginContext* context, const SoundListener* listener, ListenerHandle* handle) noexcept;
using UnregisterSoundListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

static_assert(std::is_standard_layout_v<SoundRequest> && std::is_trivially_copyable_v<SoundRequest>);
static_assert(std::is_standard_layout_v<SoundEvent> && std::is_trivially_copyable_v<SoundEvent>);
static_assert(std::is_standard_layout_v<SoundListener> && std::is_trivially_copyable_v<SoundListener>);
static_assert(SoundRequestSize == 40);
static_assert(offsetof(SoundRequest, kind) == 4);
static_assert(offsetof(SoundRequest, soundId) == 8);
static_assert(offsetof(SoundRequest, voice) == 12);
static_assert(offsetof(SoundRequest, name) == 16);
static_assert(offsetof(SoundRequest, source) == 24);
static_assert(offsetof(SoundRequest, volume) == 32);
static_assert(offsetof(SoundRequest, reserved) == 36);
static_assert(SoundEventSize == 24);
static_assert(offsetof(SoundEvent, soundId) == 4);
static_assert(offsetof(SoundEvent, source) == 8);
static_assert(offsetof(SoundEvent, decision) == 16);
static_assert(offsetof(SoundEvent, reserved) == 20);
static_assert(SoundListenerSize == 32);
static_assert(offsetof(SoundListener, flags) == 4);
static_assert(offsetof(SoundListener, priority) == 8);
static_assert(offsetof(SoundListener, reserved) == 12);
static_assert(offsetof(SoundListener, callback) == 16);
static_assert(offsetof(SoundListener, userData) == 24);

}

namespace D2RL {

/// Plays sounds, changes local sound instances, and listens for sounds before they start.
/// @side shared
/// @thread any
/// @when any
/// @origin d2rloader
/// @since 0.6.0
struct SoundService {
	static constexpr ServiceId Id         = ServiceId::Sound;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Plays a Sounds.txt row, a named sound, or a line of the local player's class.
	///
	/// A Compound row can reuse a playing instance. Two calls can give the same instance ID.
	/// D2RLoader remembers at most 64 instances for this plugin. It forgets the oldest without stopping it.
	/// The plugin can no longer change a forgotten instance.
	/// A class voice request does not use the game's 75-tick repeat rule.
	/// @param context The plugin context. It cannot be null.
	/// @param request The sound to play. It cannot be null.
	/// @param instance Receives the instance ID, or InvalidSoundInstance on failure. It can be null.
	/// @retval Success The game accepted the sound and gave an instance ID.
	/// @retval NotFound The row or name does not exist, or the source has no unit in the client copy.
	/// @retval Unavailable There is no client game session, sound is off, a listener muted the sound, the game did not
	/// start it, or D2RLoader could not store its instance. A class voice cannot start while the local player is dead
	/// or already plays a local voice.
	/// @retval InvalidArgument The request is null, its size or fields are invalid, or the source handle is malformed.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval OwnerInactive The context is null or is not a loading or active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the request or processing the sound or its output.
	/// @side client
	/// @thread ui
	/// @when any
	/// @origin d2rloader
	/// @since 0.6.0
	Sounds::PlaySoundFn playSound;

	/// Changes the volume of an instance that this plugin started.
	///
	/// A game fade can change the volume again until it ends. A volume of 0.0 can end the instance at the next sound
	/// update. A later call then gives NotFound.
	/// @param context The plugin context. It cannot be null.
	/// @param instance The sound instance.
	/// @param volume The factor from 0.0 to 1.0. D2RLoader rounds it to 0 through 255. Use 1.0 for the stock volume.
	/// @retval Success The game accepted the new volume.
	/// @retval NotFound The instance is unknown to this plugin or no longer plays.
	/// @retval InvalidArgument The volume is NaN or outside the range.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval OwnerInactive The context is null or is not a loading or active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while changing the volume.
	/// @retval Unavailable D2RLoader could not check ownership of the instance.
	/// @side client
	/// @thread ui
	/// @when any
	/// @origin d2rloader
	/// @since 0.6.0
	Sounds::SetSoundVolumeFn setSoundVolume;

	/// Stops an instance that this plugin started. The game uses the Fade Out of its row.
	///
	/// The instance ID stays known until the game removes the instance.
	/// @param context The plugin context. It cannot be null.
	/// @param instance The sound instance.
	/// @retval Success The game accepted the stop.
	/// @retval NotFound The instance is unknown to this plugin or no longer plays.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval OwnerInactive The context is null or is not a loading or active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while stopping the instance.
	/// @retval Unavailable D2RLoader could not check ownership of the instance.
	/// @side client
	/// @thread ui
	/// @when any
	/// @origin d2rloader
	/// @since 0.6.0
	Sounds::StopSoundFn stopSound;

	/// Queues a unit sound event for each client that gets updates of the unit.
	///
	/// A client plays nothing if its unit type does not have this event. For a Sounds.txt row on all clients, send
	/// your own plugin network message and call playSound on each client.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The unit to which to attach the sound event.
	/// @param unitEvent A game unit event from 1 to 104, not a Sounds.txt row. For example, 20 to 25 are player voice lines.
	/// @retval Success The game queued the event.
	/// @retval Busy The unit already has a sound event queued in this server tick.
	/// @retval NotFound The unit is not in the host copy.
	/// @retval InvalidArgument The context is null, the unit handle is invalid, or the value is outside 1 to 104.
	/// @retval NotAuthoritative This process does not host a running game.
	/// @retval WrongThread The call came from outside the host game thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while resolving the unit or queuing the event.
	/// @retval Unavailable The game returned an unknown result when queuing the event.
	/// @side server
	/// @thread game
	/// @when any
	/// @origin d2rloader
	/// @since 0.6.0
	Sounds::PlayUnitSoundFn playUnitSound;

	/// Registers a listener for sounds before they start, including sounds that plugins start.
	///
	/// The listener runs after the game checks that sound instances are enabled. A listener registered at load starts
	/// when the plugin becomes active. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context. It cannot be null.
	/// @param listener The listener descriptor. It cannot be null.
	/// @param handle Receives the listener handle. It cannot be null.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached This plugin already has 32 sound listeners.
	/// @retval InvalidArgument An argument is null, or the descriptor size or fields are invalid.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while reading listener or writing handle.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @side client
	/// @thread any
	/// @when any
	/// @origin d2rloader
	/// @since 0.6.0
	Sounds::RegisterSoundListenerFn registerSoundListener;

	/// Removes a listener registered by this plugin.
	///
	/// Removal waits for a running callback on another thread. A callback can remove a listener that is already
	/// running on its own thread without waiting for that call to finish.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle from registerSoundListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a listener that this plugin can remove.
	/// @retval InvalidArgument The context is null or the handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader cannot obtain access for this plugin.
	/// @retval Unavailable D2RLoader could not complete removal.
	/// @side client
	/// @thread any
	/// @when any
	/// @origin d2rloader
	/// @since 0.6.0
	Sounds::UnregisterSoundListenerFn unregisterSoundListener;
};

inline constexpr uint32_t SoundServiceSize                            = static_cast<uint32_t>(sizeof(SoundService));
inline constexpr uint32_t SoundServiceRequiredSize                    = SoundServiceSize;
inline constexpr uint32_t SoundServicePlaySoundFieldEnd               = static_cast<uint32_t>(offsetof(SoundService, playSound) + sizeof(Sounds::PlaySoundFn));
inline constexpr uint32_t SoundServiceSetSoundVolumeFieldEnd          = static_cast<uint32_t>(offsetof(SoundService, setSoundVolume) + sizeof(Sounds::SetSoundVolumeFn));
inline constexpr uint32_t SoundServiceStopSoundFieldEnd               = static_cast<uint32_t>(offsetof(SoundService, stopSound) + sizeof(Sounds::StopSoundFn));
inline constexpr uint32_t SoundServicePlayUnitSoundFieldEnd           = static_cast<uint32_t>(offsetof(SoundService, playUnitSound) + sizeof(Sounds::PlayUnitSoundFn));
inline constexpr uint32_t SoundServiceRegisterSoundListenerFieldEnd   = static_cast<uint32_t>(offsetof(SoundService, registerSoundListener) + sizeof(Sounds::RegisterSoundListenerFn));
inline constexpr uint32_t SoundServiceUnregisterSoundListenerFieldEnd = static_cast<uint32_t>(offsetof(SoundService, unregisterSoundListener) + sizeof(Sounds::UnregisterSoundListenerFn));

inline auto HasSoundServiceField(const SoundService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == SoundService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<SoundService> && std::is_trivially_copyable_v<SoundService>);
static_assert(offsetof(SoundService, serviceSize) == 0);
static_assert(offsetof(SoundService, serviceVersion) == 4);
static_assert(offsetof(SoundService, playSound) == 8);
static_assert(offsetof(SoundService, setSoundVolume) == 16);
static_assert(offsetof(SoundService, stopSound) == 24);
static_assert(offsetof(SoundService, playUnitSound) == 32);
static_assert(offsetof(SoundService, registerSoundListener) == 40);
static_assert(offsetof(SoundService, unregisterSoundListener) == 48);
static_assert(SoundServiceUnregisterSoundListenerFieldEnd == 56);
static_assert(SoundServiceSize == 56);

}
