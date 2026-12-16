#include <D2RLPlugin/api.h>
#include <cstdint>

namespace Data   = D2RL::PluginData;
namespace Events = D2RL::Lifecycle;

static constexpr D2RL::PluginInfo CharacterJournalPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "character-journal-sample",
	.name        = "Character Journal Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Compares a character's Strength with the value from the previous join.",
	.flags       = D2RL::PluginFlags::Server,
};

static constexpr uint32_t Strength     = 0; // Standard ItemStatCost.txt row, layer zero.
static constexpr char     JournalKey[] = "strength-at-join";

static auto ReadStrength(const D2RL::PluginContext* context, D2RL::UnitHandle unit, int32_t& strength) noexcept -> bool {
	const D2RL::StatService* stats = nullptr;
	if (context->QueryService(&stats) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasStatServiceField(stats, D2RL::StatServiceReadStatFieldEnd)) return false;
	if (stats->readStat == nullptr) return false;
	return stats->readStat(context, unit, Strength, 0, D2RL::Stats::ValueKind::Effective, &strength) == D2RL::Stats::Result::Success;
}

static auto CharacterStore(const D2RL::PluginContext* context) noexcept -> const D2RL::PluginDataService* {
	const D2RL::PluginDataService* data = nullptr;
	if (context->QueryService(&data) != D2RL::ServiceQueryResult::Success) return nullptr;
	if (!D2RL::HasPluginDataServiceField(data, D2RL::PluginDataServiceGetDataFieldEnd)) return nullptr;
	if (!D2RL::HasPluginDataServiceField(data, D2RL::PluginDataServiceSetDataFieldEnd)) return nullptr;
	if (data->getData == nullptr || data->setData == nullptr) return nullptr;
	return data;
}

static void UpdateJournal(const D2RL::PluginContext* context, D2RL::PlayerHandle player, int32_t current) noexcept {
	const auto* data = CharacterStore(context);
	if (data == nullptr) {
		context->LogWarn("Character journal: Plugin Data is unavailable.");
		return;
	}

	const Data::Target target { .structSize = Data::TargetSize, .scope = Data::Scope::Character, .handle = player };
	int32_t            previous = 0;
	uint32_t           size     = 0;
	const auto         result   = data->getData(context, &target, JournalKey, &previous, sizeof(previous), &size);
	if (result == Data::Result::NotFound) {
		D2RL::LogInfoF(context, "Strength: current=%d, previous=none", current);
	} else if (result == Data::Result::Success && size == sizeof(previous)) {
		D2RL::LogInfoF(context, "Strength: current=%d, previous=%d", current, previous);
	} else {
		D2RL::LogWarnF(context, "Character journal: expected one 32-bit value. No write (Plugin Data result %u, %u bytes).", static_cast<unsigned>(result), size);
		return;
	}

	// The host copies the value now. The normal character save persists it.
	const auto written = data->setData(context, &target, JournalKey, &current, sizeof(current));
	if (written != Data::Result::Success) D2RL::LogWarnF(context, "Character journal: could not store Strength (Plugin Data result %u).", static_cast<unsigned>(written));
}

static void __cdecl OnJoined(const D2RL::PluginContext* context, const Events::HostPlayerEvent* event, void* /*userData*/) noexcept {
	if (!D2RL::HasContext(context)) return;
	if (event == nullptr || event->structSize < Events::HostPlayerEventSize) return;
	if (event->kind != Events::HostEventKind::PlayerJoined) return;
	if (event->unit == D2RL::InvalidUnitHandle || event->player == D2RL::InvalidPlayerHandle) {
		context->LogWarn("Character journal: the join notice has no usable player or unit handle.");
		return;
	}

	int32_t current = 0;
	if (!ReadStrength(context, event->unit, current)) {
		context->LogWarn("Character journal: could not read Strength. The entry was not replaced.");
		return;
	}
	UpdateJournal(context, event->player, current);
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &CharacterJournalPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (!D2RL::HasContext(context)) return false;
	const D2RL::LifecycleService* lifecycle = nullptr;
	if (context->QueryService(&lifecycle) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasLifecycleServiceField(lifecycle, D2RL::LifecycleServiceRegisterHostPlayerListenerFieldEnd)) return false;
	if (lifecycle->registerHostPlayerListener == nullptr) return false;

	const Events::HostPlayerListener listener {
		.structSize = Events::HostPlayerListenerSize,
		.events     = Events::HostEventBit(Events::HostEventKind::PlayerJoined),
		.callback   = OnJoined,
	};
	Events::ListenerHandle handle = Events::InvalidHandle;
	const auto             result = lifecycle->registerHostPlayerListener(context, &listener, &handle);
	return result == Events::Result::Success && handle != Events::InvalidHandle;
}

// D2RLoader removes the listener on unload. The plugin keeps no player or unit handles.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
