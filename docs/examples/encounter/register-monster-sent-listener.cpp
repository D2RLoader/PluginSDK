// Pass the PluginDataService pointer as userData when registering this callback.
static void MonsterSent(const D2RL::PluginContext* context, const D2RL::Encounters::MonsterSentEvent* event, void* userData) noexcept {
	const auto* data = static_cast<const D2RL::PluginDataService*>(userData);
	const D2RL::PluginData::Target target {
		.structSize = D2RL::PluginData::TargetSize,
		.scope = D2RL::PluginData::Scope::Unit,
		.flags = D2RL::PluginData::SendToClients,
		.handle = event->monster,
	};
	const uint8_t marker = 1;
	const auto result = data->setData(context, &target, "marker", &marker, sizeof(marker));
	// Handle any result other than Success in the plugin.
}
