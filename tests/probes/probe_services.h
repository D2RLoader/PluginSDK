#pragma once

#include "probe_context.h"

#include <D2RLPlugin/api.h>
#include <cstdio>

// Freeze this file with the probes. The revision selects the surface of the tag,
// including releases that share a plugin ABI number.
using namespace D2RL;

template <typename Service, typename Check>
static void CheckService(const PluginContext* context, const char* name, ServiceId id, uint32_t version, Check check) noexcept {
	const void* raw   = nullptr;
	const auto  query = context->QueryService(id, version, &raw);
	if (query != ServiceQueryResult::Success) {
		char detail[64] {};
		std::snprintf(detail, sizeof(detail), "QueryService returned %u", static_cast<unsigned>(query));
		ReportCheck(name, false, query == ServiceQueryResult::UnsupportedVersion ? "QueryService returned UnsupportedVersion" : detail);
		return;
	}

	const auto* table = static_cast<const Service*>(raw);
	if (table == nullptr || table->serviceSize < sizeof(Service) || table->serviceVersion != version) {
		ReportCheck(name, false, "Missing table, wrong version, or table too small");
		return;
	}

	const char* failure = check(context, *table);
	ReportCheck(name, failure == nullptr, failure);
}

#if D2RL_PROBE_REVISION <= 4
	#define D2RL_PROBE_SERVICE(Type, Name, Check)                                                                                                                             \
		CheckService<Type##ServiceV1>(context, #Name, ServiceId::Name, Type##ServiceV1Version, [](const auto* ctx, const auto& table) noexcept { return Check(ctx, table); })
#else
	#define D2RL_PROBE_SERVICE(Type, Name, Check)                                                                                                                              \
		CheckService<Type##Service>(context, #Name, ServiceId::Name, Type##Service::AbiVersion, [](const auto* ctx, const auto& table) noexcept { return Check(ctx, table); })
#endif

template <typename Result, typename Descriptor, typename Handle>
static auto RegisterAndRemove(const PluginContext* context,
	const Descriptor&                              descriptor,
	Result(__cdecl* add)(const PluginContext*, const Descriptor*, Handle*) noexcept,
	Result(__cdecl* remove)(const PluginContext*, Handle) noexcept) noexcept -> bool {
	if (add == nullptr || remove == nullptr) return false;
	Handle handle {};
	if (add(context, &descriptor, &handle) != Result::Success || handle == Handle {}) return false;
	return remove(context, handle) == Result::Success;
}

template <typename Event>
static void IgnoreEvent(const PluginContext*, Event*, void*) noexcept {}

template <typename Service>
static auto CheckLifecycle(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Lifecycle;
	const DataTablesLoadedListener tables { .structSize = sizeof(tables), .callback = IgnoreEvent<const DataTablesLoadedEvent> };
	const GameplayEventListener    gameplay { .structSize = sizeof(gameplay), .kind = GameplayEventKind::GameJoined, .callback = IgnoreEvent<const GameplayEvent> };
	const bool                     tablesOk   = RegisterAndRemove(context, tables, service.registerDataTablesLoadedListener, service.unregisterDataTablesLoadedListener);
	const bool                     gameplayOk = RegisterAndRemove(context, gameplay, service.registerGameplayEventListener, service.unregisterGameplayEventListener);
#if D2RL_PROBE_REVISION >= 6
	const MonsterDeathListener death { .structSize = sizeof(death), .callback = IgnoreEvent<const MonsterDeathEvent> };
	const bool                 deathOk = RegisterAndRemove(context, death, service.registerMonsterDeathListener, service.unregisterMonsterDeathListener);
#endif
#if D2RL_PROBE_REVISION >= 7
	const CharacterCreatedListener create { .structSize = sizeof(create), .callback = IgnoreEvent<const CharacterCreatedEvent> };
	const bool                     createOk = RegisterAndRemove(context, create, service.registerCharacterCreatedListener, service.unregisterCharacterCreatedListener);
	if (!createOk) return "Character-created listener registration or removal failed";
#endif
#if D2RL_PROBE_REVISION >= 6
	if (!deathOk) return "Monster-death listener registration or removal failed";
#endif
	if (!tablesOk) return "Data-tables-loaded listener registration or removal failed";
	return gameplayOk ? nullptr : "Gameplay listener registration or removal failed";
}

static auto IgnoreUiMessage(const PluginContext*, const SharedEvents::UiMessageEvent*, void*) noexcept -> SharedEvents::UiMessageAction {
	return SharedEvents::UiMessageAction::Continue;
}

template <typename Service>
static auto CheckSharedEvents(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace SharedEvents;
	const ItemTooltipListener tooltip { .structSize = sizeof(tooltip), .callback = IgnoreEvent<ItemTooltipEvent> };
	const UiMessageListener   message { .structSize = sizeof(message), .callback = IgnoreUiMessage };
	const bool                tooltipOk = RegisterAndRemove(context, tooltip, service.registerItemTooltipListener, service.unregisterItemTooltipListener);
	const bool                messageOk = RegisterAndRemove(context, message, service.registerUiMessageListener, service.unregisterUiMessageListener);
#if D2RL_PROBE_REVISION >= 8
	const GroundItemLabelListener label { .structSize = sizeof(label), .callback = IgnoreEvent<GroundItemLabelEvent> };
	const ItemTooltipEditListener edit { .structSize = sizeof(edit), .callback = IgnoreEvent<ItemTooltipEditEvent> };
	const bool                    labelOk = RegisterAndRemove(context, label, service.registerGroundItemLabelListener, service.unregisterGroundItemLabelListener);
	const bool                    editOk  = RegisterAndRemove(context, edit, service.registerItemTooltipEditListener, service.unregisterItemTooltipEditListener);
	if (!labelOk) return "Ground-item label listener registration or removal failed";
	if (!editOk) return "Item tooltip edit listener registration or removal failed";
#endif
	if (!tooltipOk) return "Item tooltip listener registration or removal failed";
	return messageOk ? nullptr : "UI message listener registration or removal failed";
}

template <typename Service>
static auto CheckResource(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Resources;
	if (service.registerResource == nullptr || service.getRegistrationInfo == nullptr || service.unregisterResource == nullptr) return "Missing resource operation";
	char path[128] {};
	std::snprintf(path, sizeof(path), "data/d2rloader/%s/probe.txt", ProbeId);
	constexpr char             Data[] = "probe";
	const ResourceRegistration registration { .structSize = sizeof(registration), .path = path, .bytes = Data, .byteCount = sizeof(Data) - 1 };
	RegistrationHandle         handle {};
	if (service.registerResource(context, &registration, &handle) != Result::Success) return "Could not register probe resource";
	RegistrationInfo info { .structSize = sizeof(info) };
	const auto       inspected = service.getRegistrationInfo(context, handle, &info);
	const auto       removed   = service.unregisterResource(context, handle);
	return inspected == Result::Success && removed == Result::Success ? nullptr : "Could not inspect and remove probe resource";
}

template <typename Service>
static auto CheckCustomTable(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace CustomTables;
	if (service.registerTable == nullptr || service.getTableInfo == nullptr || service.copyRows == nullptr || service.unregisterTable == nullptr) return "Missing custom table operation";
	const ColumnDefinition column { .structSize = sizeof(column), .name = "value", .type = ColumnType::Dword };
	const TableRegistration
				table { .structSize = sizeof(table), .name = "probe", .banks = TableBank::Base, .rowSize = sizeof(uint32_t), .columns = &column, .columnCount = 1, .columnStride = sizeof(column) };
	TableHandle handle {};
	if (service.registerTable(context, &table, &handle) != Result::Success) return "Could not register custom table";
	TableInfo  info { .structSize = sizeof(info) };
	const auto inspected = service.getTableInfo(context, handle, TableBank::Base, &info);
	const auto copy      = service.copyRows(context, handle, TableBank::Base, 1, nullptr, 0);
	const auto removed   = service.unregisterTable(context, handle);
	if (inspected != Result::Success || info.rowSize != sizeof(uint32_t)) return "Could not inspect custom table";
	return copy == Result::Busy && removed == Result::Success ? nullptr : "Could not reject a copy before table load or remove the custom table";
}

template <typename Service>
static auto CheckPanel(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Panels;
	if (service.registerPanel == nullptr || service.getPanelInfo == nullptr || service.unregisterPanel == nullptr) return "Missing panel operation";
	if (service.openPanel == nullptr || service.closePanel == nullptr || service.togglePanel == nullptr) return "Missing panel presentation operation";
	const ChildLayoutRegistration child { .structSize = sizeof(child), .stockPanel = StockPanel::PlayerInventory, .localId = "probe_child" };
	const bool                    childOk = RegisterAndRemove(context, child, service.registerChildLayout, service.unregisterChildLayout);
	const PanelRegistration       panel { .structSize = sizeof(panel), .flags = PanelFlags::GameplayLeftSlot, .localId = "probe" };
	RegistrationHandle            handle {};
	if (service.registerPanel(context, &panel, &handle) != Result::Success) return "Could not register panel";
	PanelInfo                         info { .structSize = sizeof(info) };
	const auto                        inspected = service.getPanelInfo(context, handle, &info);
	const auto                        opened    = service.openPanel(context, handle);
	const auto                        closed    = service.closePanel(context, handle);
	const auto                        toggled   = service.togglePanel(context, handle);
	const ControllerRouteRegistration route {
		.structSize        = sizeof(route),
		.flags             = ControllerRouteFlags::PairWithPlayerInventory,
		.panel             = handle,
		.placement         = ControllerRoutePlacement::AfterPlayerInventory,
		.localizedLabelKey = "@probe",
	};
	const bool routeOk = RegisterAndRemove(context, route, service.registerControllerRoute, service.unregisterControllerRoute);
	const auto removed = service.unregisterPanel(context, handle);
	if (!childOk) return "Panel child layout registration or removal failed";
	if (!routeOk) return "Controller route registration or removal failed";
	if (opened != Result::Busy || closed != Result::Busy || toggled != Result::Busy) return "Panel actions did not reject a panel that is not active";
	return inspected == Result::Success && removed == Result::Success ? nullptr : "Could not inspect and remove the panel";
}

template <typename Service>
static auto CheckInventory(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Inventory;
	if (service.getLocalPlayer == nullptr || service.isItemTypeCodeKnown == nullptr) return "Missing inventory query";
	if (service.registerPlayerPage == nullptr || service.getRegistrationInfo == nullptr || service.unregisterPlayerPage == nullptr) return "Missing player page operation";
	const PlayerPageRegistration page { .structSize = sizeof(page), .logicalId = "probe" };
	PageRegistrationHandle       handle {};
	if (service.registerPlayerPage(context, &page, &handle) != Result::Success) return "Could not register player page";
	PageRegistrationInfo info { .structSize = sizeof(info) };
	const auto           inspected = service.getRegistrationInfo(context, handle, &info);
	const auto           removed   = service.unregisterPlayerPage(context, handle);
	PlayerHandle         player {};
	const auto           local = service.getLocalPlayer(context, &player);
	const ItemTypeFourCC itemType {
		{ 'w', 'e', 'a', 'p' }
	};
	bool       known          = true;
	const auto itemTypeResult = service.isItemTypeCodeKnown(context, itemType, &known);
	if (inspected != Result::Success || removed != Result::Success) return "Could not inspect and remove the player page";
	if (itemTypeResult != Result::OwnerInactive || known) return "Item type lookup did not reject a call during Load";
	return (local == Result::Unavailable || local == Result::Busy) && player == InvalidPlayerHandle ? nullptr : "getLocalPlayer did not report the missing player";
}

static void IgnoreHostMessage(const PluginContext*, Network::ChannelHandle, Network::PeerHandle, uint16_t, const void*, uint32_t, void*) noexcept {}

#if D2RL_PROBE_REVISION >= 7
template <typename Outcome, typename Request>
static auto PassCommand(const PluginContext*, const Request* request, void*) noexcept -> Outcome {
	request->callNext(request);
	return Outcome::PassThrough;
}

template <typename Service>
static auto CheckCommandListeners(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Network;
	constexpr auto                          ClientOpcode = ClientCommands::DropGoldOpcode;
	constexpr auto                          ServerOpcode = ServerCommands::CorrectPathOpcode;
	const ClientCommandObserverRegistration clientObserver {
		.structSize = sizeof(clientObserver),
		.opcodes    = ClientCommands::MakeOpcodeMask(ClientOpcode),
		.callback   = IgnoreEvent<const ClientCommandEvent>,
	};
	const ServerCommandObserverRegistration serverObserver {
		.structSize = sizeof(serverObserver),
		.opcodes    = ServerCommands::MakeOpcodeMask(ServerOpcode),
		.callback   = IgnoreEvent<const ServerCommandEvent>,
	};
	const ClientCommandWrapperRegistration clientWrapper {
		.structSize = sizeof(clientWrapper),
		.opcode     = ClientOpcode,
		.callback   = PassCommand<ClientCommandOutcome, ClientCommandRequest>,
	};
	const ServerCommandWrapperRegistration serverWrapper {
		.structSize = sizeof(serverWrapper),
		.opcode     = ServerOpcode,
		.callback   = PassCommand<ServerCommandOutcome, ServerCommandRequest>,
	};
	const bool clientObserverOk = RegisterAndRemove(context, clientObserver, service.observeClientCommands, service.unobserveClientCommands);
	const bool serverObserverOk = RegisterAndRemove(context, serverObserver, service.observeServerCommands, service.unobserveServerCommands);
	const bool clientWrapperOk  = RegisterAndRemove(context, clientWrapper, service.wrapClientCommand, service.unwrapClientCommand);
	const bool serverWrapperOk  = RegisterAndRemove(context, serverWrapper, service.wrapServerCommand, service.unwrapServerCommand);
	#if D2RL_PROBE_REVISION >= 8
	const OutgoingClientCommandWrapperRegistration outgoingWrapper {
		.structSize = sizeof(outgoingWrapper),
		.opcode     = ClientOpcode,
		.callback   = PassCommand<OutgoingClientCommandOutcome, OutgoingClientCommandRequest>,
	};
	if (!RegisterAndRemove(context, outgoingWrapper, service.wrapOutgoingClientCommand, service.unwrapOutgoingClientCommand)) return "Outgoing command wrapper registration or removal failed";
	#endif
	if (!clientObserverOk || !serverObserverOk) return "Command observer registration or removal failed";
	return clientWrapperOk && serverWrapperOk ? nullptr : "Incoming command wrapper registration or removal failed";
}
#endif

template <typename Service>
static auto CheckNetwork(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Network;
#if D2RL_PROBE_REVISION >= 7
	const char* commandFailure = CheckCommandListeners(context, service);
#endif
	if (service.registerChannel == nullptr || service.getChannelInfo == nullptr || service.unregisterChannel == nullptr) return "Missing channel operation";
	const ChannelRegistration channel { .structSize = sizeof(channel), .localChannelId = 1, .compatibilityToken = 1, .hostMessage = IgnoreHostMessage };
	ChannelHandle             handle {};
	if (service.registerChannel(context, &channel, &handle) != Result::Success) return "Could not register probe channel";
	ChannelInfo info { .structSize = sizeof(info) };
	const auto  inspected = service.getChannelInfo(context, handle, &info);
	const auto  removed   = service.unregisterChannel(context, handle);
	if (inspected != Result::Success || removed != Result::Success) return "Could not inspect and remove probe channel";
#if D2RL_PROBE_REVISION >= 7
	return commandFailure;
#else
	return nullptr;
#endif
}

static auto IgnoreAction(const PluginContext*, const Input::ActionEvent*, void*) noexcept -> Input::ActionResult {
	return Input::ActionResult::Ignored;
}

#if D2RL_PROBE_REVISION >= 7
static auto IgnoreKey(const PluginContext*, const Input::KeyEvent*, void*) noexcept -> Input::KeyEventResult {
	return Input::KeyEventResult::Continue;
}
#endif

template <typename Service>
static auto CheckInput(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Input;
#if D2RL_PROBE_REVISION >= 7
	const KeyListenerRegistration key { .structSize = sizeof(key), .callback = IgnoreKey };
	const bool                    keyOk = RegisterAndRemove(context, key, service.registerKeyListener, service.unregisterKeyListener);
#endif
	if (service.registerAction == nullptr || service.getBinding == nullptr || service.unregisterAction == nullptr) return "Missing action operation";
	const ActionRegistration action { .structSize = sizeof(action), .logicalId = "probe", .displayName = "SDK probe", .category = "", .callback = IgnoreAction };
	ActionHandle             handle {};
	if (service.registerAction(context, &action, &handle) != Result::Success) return "Could not register probe action";
	Binding    binding {};
	const auto inspected = service.getBinding(context, handle, BindingSlot::Primary, &binding);
	const auto removed   = service.unregisterAction(context, handle);
#if D2RL_PROBE_REVISION >= 7
	if (!keyOk) return "Key listener registration or removal failed";
#endif
	return inspected == Result::Success && removed == Result::Success ? nullptr : "Could not inspect and remove probe action";
}

template <typename Service>
static auto CheckDataTable(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace DataTables;
	if (service.getTable == nullptr || service.getRow == nullptr || service.findRowById == nullptr || service.findRowByCode == nullptr) return "Missing data table read operation";
	constexpr auto BankId = Bank::Lod;
	constexpr auto Table  = TableId::PlayerClass;
	TableView      table { .structSize = sizeof(table) };
	RowView        row { .structSize = sizeof(row) };
	const auto     tableResult = service.getTable(context, BankId, Table, &table);
	const auto     rowResult   = service.getRow(context, BankId, Table, 0, &row);
	const auto     idResult    = service.findRowById(context, BankId, TableId::Skills, 0, &row);
	const auto     codeResult  = service.findRowByCode(context, BankId, TableId::Items, 0, &row);
	if (tableResult == Result::Unavailable || tableResult == Result::Busy) {
		return rowResult == tableResult && idResult == tableResult && codeResult == tableResult ? nullptr : "Data table reads returned different pre-load results";
	}

	if (tableResult != Result::Success || rowResult != Result::Success) return "Could not read game data table and row";
	return idResult == Result::Success && codeResult == Result::NotFound ? nullptr : "Unexpected result for game table lookup by ID or code";
}

template <typename Service>
static auto CheckDiagnostics(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Diagnostics;
	if (service.queryHookStatus == nullptr) return "Missing queryHookStatus";
	const HookQuery query { .structSize = sizeof(query), .expected = ProbeImageSignature, .expectedSize = sizeof(ProbeImageSignature) - 1 };
	HookStatus      status { .structSize = sizeof(status) };
	if (service.queryHookStatus(context, &query, &status) != Result::Success) return "Could not query game image signature";
	if (status.state != ModificationState::Unchanged) return "Game image signature differs";
#if D2RL_PROBE_REVISION >= 6
	if (service.enumerateModificationRanges == nullptr) return "Missing enumerateModificationRanges";
	uint32_t count = 0;
	if (service.enumerateModificationRanges(context, &query, nullptr, 0, &count) != Result::Success || count != 0) return "Game image signature has modification ranges";
#endif
#if D2RL_PROBE_REVISION >= 8
	if (service.enumerateTrackedModifications == nullptr) return "Missing enumerateTrackedModifications";
	const auto tracked = service.enumerateTrackedModifications(context, nullptr, 0, &count);
	if (tracked != (count == 0 ? Result::Success : Result::BufferTooSmall)) return "Could not count tracked modifications";
#endif
	return nullptr;
}

template <typename Service>
static auto CheckGameRule(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace GameRules;
#if D2RL_PROBE_REVISION >= 8
	const TownRule rule { .structSize = sizeof(rule), .callback = IgnoreEvent<TownRuleEvent> };
	if (!RegisterAndRemove(context, rule, service.registerTownRule, service.unregisterTownRule)) return "Town rule registration or removal failed";
#endif
	if (service.getRuntimeMaxSkillLevel == nullptr) return "Missing getRuntimeMaxSkillLevel";
	uint32_t   maximum = 0;
	const auto result  = service.getRuntimeMaxSkillLevel(context, 0, &maximum);
	return result == Result::Busy || result == Result::Unavailable || (result == Result::Success && maximum != 0) ? nullptr : "Could not query the skill level limit";
}

template <typename Service>
static auto CheckWidget(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Widgets;
	if (service.findPanel == nullptr) return "Missing findPanel";
	WidgetHandle widget {};
	const auto   result = service.findPanel(context, ProbeId, &widget);
	return (result == Result::Busy || result == Result::Unavailable || result == Result::NotFound) && widget == InvalidHandle ? nullptr : "findPanel did not report the missing panel";
}

static void IgnoreThreadCallback(const PluginContext*, void*) noexcept {}

template <typename Service>
static auto CheckThreads(const PluginContext* context, const Service& service) noexcept -> const char* {
	using Threads::Result;
	if (service.runOnUiThread == nullptr || service.runOnGameThread == nullptr) return "Missing thread queue operation";
	const auto ui = service.runOnUiThread(context, IgnoreThreadCallback, nullptr);
	ReportCheck("ThreadUiAtLoad", ui == Result::Success, "runOnUiThread did not accept a callback during Load");
	const auto game = service.runOnGameThread(context, IgnoreThreadCallback, nullptr);
	return game == Result::OwnerInactive ? nullptr : "runOnGameThread did not reject a callback during Load";
}

template <typename Service>
static auto CheckLocalization(const PluginContext* context, const Service& service) noexcept -> const char* {
	using Localization::Result;
	if (service.getStringById == nullptr || service.getStringByKey == nullptr) return "Missing localization lookup";
	const auto byId  = service.getStringById(context, UINT32_MAX, nullptr, 0, nullptr);
	const auto byKey = service.getStringByKey(context, ProbeId, nullptr, 0, nullptr);
	return byId == Result::InvalidArgument && byKey == Result::NotFound ? nullptr : "Unexpected result for invalid localization ID or missing key";
}

template <typename Service>
static auto CheckItem(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Items;
	if (service.getItemInfo == nullptr) return "Missing getItemInfo";
	ItemInfo   info { .structSize = sizeof(info) };
	const auto result = service.getItemInfo(context, InvalidItemHandle, &info);
	return result == Result::InvalidArgument || result == Result::Busy || result == Result::Unavailable ? nullptr : "getItemInfo did not reject the invalid handle";
}

#if D2RL_PROBE_REVISION >= 4
template <typename Service>
static auto CheckHttp(const PluginContext* context, const Service& service) noexcept -> const char* {
	using namespace Http;
	if (service.send == nullptr || service.cancel == nullptr) return "Missing HTTP operation";
	RequestHandle handle {};
	const auto    send   = service.send(context, nullptr, nullptr, nullptr, &handle);
	const auto    cancel = service.cancel(context, handle);
	return send == Result::InvalidArgument && cancel == Result::InvalidArgument ? nullptr : "HTTP operations did not reject invalid requests";
}

static auto IgnoreItemInteraction(const PluginContext*, const ItemInteractions::ItemInteractionEvent*, void*) noexcept -> ItemInteractions::Decision {
	return ItemInteractions::Decision::Continue;
}

template <typename Service>
static auto CheckItemInteraction(const PluginContext* context, const Service& service) noexcept -> const char* {
	const ItemInteractions::ItemInteractionListener listener { .structSize = sizeof(listener), .callback = IgnoreItemInteraction };
	return RegisterAndRemove(context, listener, service.registerListener, service.unregisterListener) ? nullptr : "Item interaction listener registration or removal failed";
}
#endif

#if D2RL_PROBE_REVISION >= 5
template <typename Request, typename Decision>
static auto IgnoreEncounter(const PluginContext*, const Request*, Decision*, void*) noexcept -> Encounters::Result {
	return Encounters::Result::Success;
}

static auto CheckEncounter(const PluginContext* context, const EncounterService& service) noexcept -> const char* {
	using namespace Encounters;
	const ProviderRegistration provider {
		.structSize   = sizeof(provider),
		.decideHerald = IgnoreEncounter<HeraldRequest, HeraldDecision>,
		.decideBoss   = IgnoreEncounter<BossRequest, BossDecision>,
	#if D2RL_PROBE_REVISION >= 7
		.decideAura = IgnoreEncounter<AuraRequest, AuraDecision>,
	#endif
	};
	return RegisterAndRemove(context, provider, service.registerProvider, service.unregisterProvider) ? nullptr : "Encounter provider registration or removal failed";
}
#endif

#if D2RL_PROBE_REVISION >= 6
static auto CheckMutation(const PluginContext* context, const MutationService& service) noexcept -> const char* {
	using namespace Mutations;
	if (service.beginTransaction == nullptr || service.cancelTransaction == nullptr) return "Missing transaction operation";
	TransactionHandle transaction {};
	if (service.beginTransaction(context, &transaction) != Result::Success) return "Could not begin an empty mutation transaction";
	return service.cancelTransaction(context, transaction) == Result::Success ? nullptr : "Could not cancel the empty mutation transaction";
}

static auto CheckOverlay(const PluginContext* context, const OverlayService& service) noexcept -> const char* {
	using namespace Overlay;
	const CallbackRegistration frame { .structSize = sizeof(frame), .phase = Phase::AfterGameUi, .callback = IgnoreEvent<const Frame> };
	if (!RegisterAndRemove(context, frame, service.registerFrameCallback, service.unregisterFrameCallback)) return "Overlay callback registration or removal failed";
	if (service.getMetrics == nullptr) return "Missing overlay metrics operation";
	Metrics metrics { .structSize = sizeof(metrics) };
	return service.getMetrics(context, &metrics) == Result::NotReady ? nullptr : "Overlay metrics did not report the missing UI";
}

static auto CheckCommunication(const PluginContext* context, const PluginCommunicationService& service) noexcept -> const char* {
	using namespace PluginCommunication;
	const EventSubscription event { .structSize = sizeof(event), .publisherPluginId = ProbeId, .name = "probe", .minimumVersion = 1, .callback = IgnoreEvent<const EventView> };
	const bool              subscribed = RegisterAndRemove(context, event, service.subscribeEvent, service.unsubscribeEvent);
	if (!subscribed) return "Plugin event subscription or removal failed";
	if (service.acquireService == nullptr) return "Missing acquireService";
	const AcquireServiceRequest request {
		.structSize       = sizeof(request),
		.providerPluginId = ProbeId,
		.name             = "probe",
		.minimumVersion   = 1,
		.minimumTableSize = sizeof(uint32_t),
	};
	AcquiredService acquired { .structSize = sizeof(acquired) };
	return service.acquireService(context, &request, &acquired) == Result::NotFound ? nullptr : "Plugin service lookup did not report a missing publication";
}
#endif

#if D2RL_PROBE_REVISION >= 7
static auto CheckCombat(const PluginContext* context, const CombatService& service) noexcept -> const char* {
	using namespace Combat;
	const CrushingBlowListener    blow { .structSize = sizeof(blow), .callback = IgnoreEvent<CrushingBlowEvent> };
	const TimedStateListener      state { .structSize = sizeof(state), .stateId = AnyState, .callback = IgnoreEvent<TimedStateEvent> };
	const ItemEffectListener      effect { .structSize = sizeof(effect), .handler = AnyHandler, .callback = IgnoreEvent<ItemEffectEvent> };
	const ProcCastListener        proc { .structSize = sizeof(proc), .callback = IgnoreEvent<ProcCastEvent> };
	const ReflectedDamageListener reflection { .structSize = sizeof(reflection), .callback = IgnoreEvent<ReflectedDamageEvent> };
	const SkillCostListener       cost { .structSize = sizeof(cost), .callback = IgnoreEvent<SkillCostEvent> };
	const DamageListener          damage { .structSize = sizeof(damage), .callback = IgnoreEvent<DamageEvent> };
	const bool                    blowOk       = RegisterAndRemove(context, blow, service.registerCrushingBlowListener, service.unregisterListener);
	const bool                    stateOk      = RegisterAndRemove(context, state, service.registerTimedStateListener, service.unregisterListener);
	const bool                    effectOk     = RegisterAndRemove(context, effect, service.registerItemEffectListener, service.unregisterListener);
	const bool                    procOk       = RegisterAndRemove(context, proc, service.registerProcCastListener, service.unregisterListener);
	const bool                    reflectionOk = RegisterAndRemove(context, reflection, service.registerReflectedDamageListener, service.unregisterListener);
	const bool                    costOk       = RegisterAndRemove(context, cost, service.registerSkillCostListener, service.unregisterListener);
	const bool                    damageOk     = RegisterAndRemove(context, damage, service.registerDamageListener, service.unregisterListener);
	if (!blowOk) return "Crushing blow listener registration or removal failed";
	if (!stateOk) return "Timed state listener registration or removal failed";
	if (!effectOk) return "Item effect listener registration or removal failed";
	if (!procOk) return "Proc cast listener registration or removal failed";
	if (!reflectionOk) return "Reflected damage listener registration or removal failed";
	if (!costOk) return "Skill cost listener registration or removal failed";
	return damageOk ? nullptr : "Damage listener registration or removal failed";
}

static auto CheckStats(const PluginContext* context, const StatService& service) noexcept -> const char* {
	using namespace Stats;
	const StatRule rule { .structSize = sizeof(rule), .callback = IgnoreEvent<StatRuleEvent> };
	if (!RegisterAndRemove(context, rule, service.registerStatRule, service.unregisterStatRule)) return "Stat rule registration or removal failed";
	if (service.readUnitStat == nullptr || service.refreshUnitStat == nullptr || service.setUnitStat == nullptr) return "Missing unit stat operation";
	int32_t    value   = 0;
	const auto read    = service.readUnitStat(context, nullptr, 0, 0, ValueKind::Base, &value);
	const auto refresh = service.refreshUnitStat(context, nullptr, 0);
	const auto set     = service.setUnitStat(context, nullptr, 0, 0, 0);
	return read == Result::InvalidArgument && refresh == Result::InvalidArgument && set == Result::InvalidArgument ? nullptr : "Stat operations did not reject a missing unit";
}

static void __cdecl IgnoreChatCommand(const PluginContext*, const char*, void*) noexcept {}

// A headless host has the service, but each client slot refuses the call before it checks the arguments.
static auto CheckChat(const PluginContext* context, const ChatCommandService& service) noexcept -> const char* {
	using namespace ChatCommands;
	if (service.registerCommand == nullptr || service.unregisterCommand == nullptr || service.reply == nullptr) return "Missing chat command operation";
	if (service.registerCommand(context, "probe", IgnoreChatCommand, nullptr) != Result::Unavailable) return "Command registration was not refused in a headless server";
	if (service.unregisterCommand(context, "probe") != Result::Unavailable) return "Command removal was not refused in a headless server";
	if (service.reply(context, "probe") != Result::Unavailable) return "Command reply was not refused in a headless server";
	#if D2RL_PROBE_REVISION >= 8
	if (service.postLocalLine == nullptr) return "Missing local chat line operation";
	if (service.postLocalLine(context, "probe") != Result::Unavailable) return "Local chat line was not refused in a headless server";
	#endif
	return nullptr;
}
#endif

static void CheckServices(const PluginContext* context) noexcept {
	D2RL_PROBE_SERVICE(Lifecycle, Lifecycle, CheckLifecycle);
	D2RL_PROBE_SERVICE(Resource, Resource, CheckResource);
	D2RL_PROBE_SERVICE(CustomTable, CustomTable, CheckCustomTable);
	D2RL_PROBE_SERVICE(Panel, Panel, CheckPanel);
	D2RL_PROBE_SERVICE(Inventory, Inventory, CheckInventory);
	D2RL_PROBE_SERVICE(Network, Network, CheckNetwork);
	D2RL_PROBE_SERVICE(Input, Input, CheckInput);
	D2RL_PROBE_SERVICE(DataTable, DataTable, CheckDataTable);
	D2RL_PROBE_SERVICE(SharedEvent, SharedEvent, CheckSharedEvents);
	D2RL_PROBE_SERVICE(Diagnostics, Diagnostics, CheckDiagnostics);
	D2RL_PROBE_SERVICE(GameRule, GameRule, CheckGameRule);
	D2RL_PROBE_SERVICE(Widget, Widget, CheckWidget);
	D2RL_PROBE_SERVICE(Thread, Thread, CheckThreads);
	D2RL_PROBE_SERVICE(Localization, Localization, CheckLocalization);
	D2RL_PROBE_SERVICE(Item, Item, CheckItem);
#if D2RL_PROBE_REVISION >= 4
	D2RL_PROBE_SERVICE(Http, Http, CheckHttp);
	D2RL_PROBE_SERVICE(ItemInteraction, ItemInteraction, CheckItemInteraction);
#endif
#if D2RL_PROBE_REVISION >= 5
	D2RL_PROBE_SERVICE(Encounter, Encounter, CheckEncounter);
#endif
#if D2RL_PROBE_REVISION >= 6
	D2RL_PROBE_SERVICE(Mutation, Mutation, CheckMutation);
	D2RL_PROBE_SERVICE(Overlay, Overlay, CheckOverlay);
	D2RL_PROBE_SERVICE(PluginCommunication, PluginCommunication, CheckCommunication);
#endif
#if D2RL_PROBE_REVISION >= 7
	D2RL_PROBE_SERVICE(ChatCommand, ChatCommand, CheckChat);
	D2RL_PROBE_SERVICE(Combat, Combat, CheckCombat);
	D2RL_PROBE_SERVICE(Stat, Stat, CheckStats);
#endif
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const PluginContext* context) noexcept -> bool {
	if (CheckContext(context)) CheckServices(context);
	ReportEnd();
	return true;
}
