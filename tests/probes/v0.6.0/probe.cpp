static constexpr char ProbeId[] = "d2rl.probe.v0_6_0";
#define D2RL_PROBE_REVISION 9
#include "../probe_context.h"

#include <D2RLPlugin/api.h>

// The shared checks stay frozen with the released probes. This probe runs them from its own load export,
// so the load export of the shared file gets another name here. D2RLoader does not call it.
#define D2RLoaderLoadPlugin LoadReleasedChecks
#include "../probe_services.h"
#undef D2RLoaderLoadPlugin

// The seven new services have only function slots after their size and version fields.
template <typename Service>
static auto HasAllSlots(const Service& service) noexcept -> bool {
	constexpr size_t First = 2 * sizeof(uint32_t);
	static_assert((sizeof(Service) - First) % sizeof(void*) == 0);
	const auto* bytes = reinterpret_cast<const char*>(&service);
	for (size_t offset = First; offset < sizeof(Service); offset += sizeof(void*)) {
		const void* slot = nullptr;
		std::memcpy(&slot, bytes + offset, sizeof(slot));
		if (slot == nullptr) return false;
	}
	return true;
}

// Each call below returns before it reads the game, a player, or a session.
static auto CheckUnits(const PluginContext* context, const UnitService& service) noexcept -> const char* {
	using namespace Units;
	constexpr auto Refused = Result::InvalidArgument;
	if (!HasAllSlots(service)) return "Missing unit operation";
	if (service.handleFromIdentity(context, nullptr, nullptr) != Refused) return "handleFromIdentity did not reject a missing identity";
	if (service.handleFromPlayer(context, InvalidPlayerHandle, nullptr) != Refused) return "handleFromPlayer did not reject a missing output";
	if (service.handleFromItem(context, InvalidItemHandle, nullptr) != Refused) return "handleFromItem did not reject a missing output";
	if (service.handleFromNative(context, nullptr, nullptr) != Refused) return "handleFromNative did not reject a missing unit";
	if (service.toPlayerHandle(context, InvalidUnitHandle, nullptr) != Refused) return "toPlayerHandle did not reject a missing output";
	if (service.toItemHandle(context, InvalidUnitHandle, nullptr) != Refused) return "toItemHandle did not reject a missing output";
	if (service.getUnitInfo(context, InvalidUnitHandle, nullptr) != Refused) return "getUnitInfo did not reject a missing output";
	if (service.getPlayerInfo(context, InvalidUnitHandle, nullptr) != Refused) return "getPlayerInfo did not reject a missing output";
	if (service.getMonsterInfo(context, InvalidUnitHandle, nullptr) != Refused) return "getMonsterInfo did not reject a missing output";
	if (service.getLocalPlayer(context, nullptr) != Refused) return "getLocalPlayer did not reject a missing output";
	if (service.forEachPlayer(context, nullptr, nullptr, nullptr) != Refused) return "forEachPlayer did not reject a missing visitor";
	if (service.forEachUnit(context, nullptr, nullptr, nullptr, nullptr) != Refused) return "forEachUnit did not reject a missing query";
	if (service.getSessionInfo(context, nullptr) != Refused) return "getSessionInfo did not reject a missing output";
	if (service.rollUnitRandom(context, InvalidUnitHandle, 0, nullptr) != Refused) return "rollUnitRandom did not reject a missing output";
	if (service.isMonsterOfType(context, InvalidUnitHandle, 0, nullptr) != Refused) return "isMonsterOfType did not reject a missing output";
	if (service.withNativePlayer(context, InvalidPlayerHandle, nullptr, nullptr) != Refused) return "withNativePlayer did not reject an invalid player and missing callback";
	return service.withNativeUnit(context, InvalidUnitHandle, nullptr, nullptr) == Refused ? nullptr : "withNativeUnit did not reject an invalid unit and missing callback";
}

static auto CheckSkills(const PluginContext* context, const SkillService& service) noexcept -> const char* {
	using namespace Skills;
	constexpr auto Refused = Units::Result::InvalidArgument;
	if (!HasAllSlots(service)) return "Missing skill operation";
	if (service.getSkillLevel(context, InvalidUnitHandle, 0, InvalidUnitHandle, LevelKind::Base, nullptr) != Refused) return "getSkillLevel did not reject a missing output";
	if (service.getActiveSkills(context, InvalidUnitHandle, nullptr) != Refused) return "getActiveSkills did not reject a missing output";
	if (service.forEachSkill(context, InvalidUnitHandle, nullptr, nullptr, nullptr) != Refused) return "forEachSkill did not reject a missing visitor";
	if (service.evaluateSkillCalc(context, InvalidUnitHandle, 0, 1, SkillCalcField::Invalid, nullptr) != Refused) return "evaluateSkillCalc did not reject a missing output";
	if (service.evaluateCalc(context, InvalidUnitHandle, 0, 1, 0, nullptr) != Refused) return "evaluateCalc did not reject a missing output";
	SkillCalcField field {};
	return service.findSkillCalcField(context, "__probe_missing__", &field) == Units::Result::NotFound ? nullptr : "findSkillCalcField did not report an unknown column";
}

static auto CheckPluginData(const PluginContext* context, const PluginDataService& service) noexcept -> const char* {
	using namespace PluginData;
	if (!HasAllSlots(service)) return "Missing plugin data operation";
	const CharacterDataListener character { .structSize = sizeof(character), .callback = IgnoreEvent<const CharacterDataEvent> };
	const DataChangedListener   changed { .structSize = sizeof(changed), .callback = IgnoreEvent<const DataChangedEvent> };
	if (!RegisterAndRemove(context, character, service.registerCharacterDataListener, service.unregisterCharacterDataListener)) return "Character data listener registration or removal failed";
	if (!RegisterAndRemove(context, changed, service.registerDataChangedListener, service.unregisterDataChangedListener)) return "Data change listener registration or removal failed";
	if (service.setData(context, nullptr, "probe", nullptr, 0) != Result::InvalidArgument) return "setData did not reject a missing target";
	if (service.getData(context, nullptr, "probe", nullptr, 0, nullptr) != Result::InvalidArgument) return "getData did not reject a missing target";
	if (service.removeData(context, nullptr, "probe") != Result::InvalidArgument) return "removeData did not reject a missing target";
	return service.forEachKey(context, nullptr, nullptr, nullptr) == Result::InvalidArgument ? nullptr : "forEachKey did not reject a missing callback";
}

static auto CheckWorldListeners(const PluginContext* context, const WorldService& service) noexcept -> const char* {
	using namespace World;
	const TreasureRollListenerRegistration   treasure { .structSize = sizeof(treasure), .callback = IgnoreEncounter<TreasureRollEvent, TreasureRollDecision> };
	const LevelEntryListenerRegistration     entry { .structSize = sizeof(entry), .callback = IgnoreEncounter<LevelEntryEvent, LevelEntryDecision> };
	const ObjectOperateListenerRegistration  operate { .structSize = sizeof(operate), .callback = IgnoreEncounter<ObjectOperateEvent, OperationEdit> };
	const NpcServiceListenerRegistration     npc { .structSize = sizeof(npc), .callback = IgnoreEncounter<NpcServiceEvent, OperationEdit> };
	const LevelGeneratedListenerRegistration generated { .structSize = sizeof(generated), .callback = IgnoreEvent<const LevelGeneratedEvent> };
	if (!RegisterAndRemove(context, treasure, service.registerTreasureRollListener, service.unregisterTreasureRollListener)) return "Treasure roll listener registration or removal failed";
	if (!RegisterAndRemove(context, entry, service.registerLevelEntryListener, service.unregisterListener)) return "Level entry listener registration or removal failed";
	if (!RegisterAndRemove(context, operate, service.registerObjectOperateListener, service.unregisterListener)) return "Object operation listener registration or removal failed";
	if (!RegisterAndRemove(context, npc, service.registerNpcServiceListener, service.unregisterListener)) return "NPC service listener registration or removal failed";
	return RegisterAndRemove(context, generated, service.registerLevelGeneratedListener, service.unregisterListener) ? nullptr : "Level generation listener registration or removal failed";
}

static auto CheckWorld(const PluginContext* context, const WorldService& service) noexcept -> const char* {
	using namespace World;
	constexpr auto Refused = Result::InvalidArgument;
	if (!HasAllSlots(service)) return "Missing world operation";
	if (const char* failure = CheckWorldListeners(context, service)) return failure;
	if (service.rollTreasureClass(context, nullptr, nullptr) != Refused) return "rollTreasureClass did not reject a missing request";
	if (service.getUnitRoom(context, InvalidUnitHandle, nullptr) != Refused) return "getUnitRoom did not reject a missing output";
	if (service.forEachNearbyRoom(context, nullptr, nullptr, nullptr, nullptr) != Refused) return "forEachNearbyRoom did not reject a missing callback";
	if (service.forEachUnitInRoom(context, nullptr, 0, nullptr, nullptr, nullptr) != Refused) return "forEachUnitInRoom did not reject a missing callback";
	if (service.findFreeTile(context, 0, nullptr, 0, nullptr) != Refused) return "findFreeTile did not reject a missing point";
	if (service.movePlayerToLevel(context, InvalidUnitHandle, 0, nullptr) != Refused) return "movePlayerToLevel did not reject level 0";
	if (service.revealLevelMap(context, InvalidUnitHandle, 0) != Refused) return "revealLevelMap did not reject level 0";
	if (service.getObjectInfo(context, InvalidUnitHandle, nullptr) != Refused) return "getObjectInfo did not reject a missing output";
	if (service.canOperateObject(context, InvalidUnitHandle, InvalidUnitHandle, nullptr) != Refused) return "canOperateObject did not reject a missing output";
	if (service.operateObject(context, InvalidUnitHandle, InvalidUnitHandle, 2) != Refused) return "operateObject did not reject an unknown flag";
	if (service.applyShrineEffect(context, InvalidUnitHandle, 0, InvalidUnitHandle) != Result::OwnerInactive) return "applyShrineEffect did not refuse a plugin that is still loading";
	if (service.getQuestFlag(context, InvalidUnitHandle, 0, 0, nullptr) != Refused) return "getQuestFlag did not reject a missing output";
	if (service.setQuestFlag(context, InvalidUnitHandle, 48, 0, false) != Refused) return "setQuestFlag did not reject quest state 48";
	if (service.openPortal(context, nullptr, nullptr) != Refused) return "openPortal did not reject a missing request";
	if (service.isWaypointActive(context, InvalidUnitHandle, 0, nullptr) != Refused) return "isWaypointActive did not reject level 0";
	return service.activateWaypoint(context, InvalidUnitHandle, 0) == Refused ? nullptr : "activateWaypoint did not reject level 0";
}

// A headless load has no UI thread, so each local sound call stops at the thread check.
static auto CheckSounds(const PluginContext* context, const SoundService& service) noexcept -> const char* {
	using namespace Sounds;
	if (!HasAllSlots(service)) return "Missing sound operation";
	const SoundListener listener { .structSize = sizeof(listener), .callback = IgnoreEvent<SoundEvent> };
	if (!RegisterAndRemove(context, listener, service.registerSoundListener, service.unregisterSoundListener)) return "Sound listener registration or removal failed";
	if (service.playSound(context, nullptr, nullptr) != Result::WrongThread) return "playSound was not refused outside the UI thread";
	if (service.setSoundVolume(context, 0, 1.0F) != Result::WrongThread) return "setSoundVolume was not refused outside the UI thread";
	if (service.stopSound(context, 0) != Result::WrongThread) return "stopSound was not refused outside the UI thread";
	return service.playUnitSound(context, InvalidUnitHandle, 0) == Result::NotAuthoritative ? nullptr : "playUnitSound was not refused before a hosted session";
}

// Registration installs a native slot that no function removes, so the probe only checks refusals.
static auto CheckGameFunctions(const PluginContext* context, const GameFunctionService& service) noexcept -> const char* {
	using namespace GameFunctions;
	constexpr auto Refused = Result::InvalidArgument;
	constexpr auto Outside = Result::OutsideCallback;
	if (!HasAllSlots(service)) return "Missing game function operation";
	MonsterAiWrapHandle wrapper {};
	if (service.wrapMonsterAi(context, nullptr, &wrapper) != Refused) return "wrapMonsterAi did not reject a missing registration";
	if (service.unwrapMonsterAi(context, InvalidMonsterAiWrapHandle) != Refused) return "unwrapMonsterAi did not reject an empty handle";
	FunctionHandle function {};
	if (service.registerSkillFunction(context, nullptr, &function) != Refused) return "registerSkillFunction did not reject a missing registration";
	if (service.registerMissileFunction(context, nullptr, &function) != Refused) return "registerMissileFunction did not reject a missing registration";
	if (service.registerObjectFunction(context, nullptr, &function) != Refused) return "registerObjectFunction did not reject a missing registration";
	if (service.registerItemEffectFunction(context, nullptr, &function) != Refused) return "registerItemEffectFunction did not reject a missing registration";
	if (service.registerMonsterAiFunction(context, nullptr, &function) != Refused) return "registerMonsterAiFunction did not reject a missing registration";
	if (service.registerSkillDescriptionFunction(context, nullptr, &function) != Refused) return "registerSkillDescriptionFunction did not reject a missing registration";
	int32_t          value = 0;
	RowBindingHandle binding {};
	uint32_t         count = 0;
	if (service.evaluateMissileCalc(context, InvalidUnitHandle, 0, &value) != Refused) return "evaluateMissileCalc did not reject a missing missile";
	if (service.bindFunctionToRow(context, nullptr, &binding) != Refused) return "bindFunctionToRow did not reject a missing request";
	if (service.unbindFunctionFromRow(context, InvalidRowBindingHandle) != Refused) return "unbindFunctionFromRow did not reject an empty binding";
	if (service.getRowBindingInfo(context, InvalidRowBindingHandle, DataTables::Bank {}, nullptr) != Refused) return "getRowBindingInfo did not reject a missing output";
	if (service.forEachFunction(context, GameFunctions::FunctionKind::HostSkillStart, nullptr, nullptr, &count) != Refused) return "forEachFunction did not reject a missing visitor";
	if (service.callPreviousFunction(context, nullptr, nullptr) != Outside) return "callPreviousFunction was not refused outside a callback";
	if (service.callStockFunction(context, nullptr, 0, nullptr) != Outside) return "callStockFunction was not refused outside a callback";
	if (service.aiAttack(context, nullptr, InvalidUnitHandle, 0) != Outside) return "aiAttack was not refused outside a callback";
	if (service.aiUseSkill(context, nullptr, 0, InvalidUnitHandle, 0, 0) != Outside) return "aiUseSkill was not refused outside a callback";
	if (service.aiMoveTo(context, nullptr, InvalidUnitHandle, 0, 0, AiMoveMode::Approach) != Outside) return "aiMoveTo was not refused outside a callback";
	if (service.aiFlee(context, nullptr, 0, 0, 0) != Outside) return "aiFlee was not refused outside a callback";
	return service.aiIdle(context, nullptr, 0) == Outside ? nullptr : "aiIdle was not refused outside a callback";
}

// A server has the table, but each operation refuses before it reads its arguments.
static auto CheckGraphics(const PluginContext* context, const GraphicsService& service) noexcept -> const char* {
	using namespace Graphics;
	constexpr auto Refused = Result::NotAuthoritative;
	if (!HasAllSlots(service)) return "Missing graphics operation";
	const DeviceListenerRegistration device { .structSize = sizeof(device), .callback = IgnoreEvent<const DeviceEvent> };
	const RenderListenerRegistration render { .structSize = sizeof(render), .phase = Overlay::Phase::AfterGameUi, .callback = IgnoreEvent<const RenderFrame> };
	ListenerHandle                   handle = InvalidListenerHandle;
	if (service.getDeviceInfo(context, nullptr) != Refused) return "getDeviceInfo was not refused in a server";
	if (service.registerDeviceListener(context, &device, &handle) != Refused) return "registerDeviceListener was not refused in a server";
	if (service.registerRenderListener(context, &render, &handle) != Refused) return "registerRenderListener was not refused in a server";
	if (handle != InvalidListenerHandle) return "A refused graphics registration wrote a handle";
	return service.unregisterListener(context, InvalidListenerHandle) == Refused ? nullptr : "unregisterListener was not refused in a server";
}

static void CheckAddedServices(const PluginContext* context) noexcept {
	D2RL_PROBE_SERVICE(Unit, Unit, CheckUnits);
	D2RL_PROBE_SERVICE(Skill, Skill, CheckSkills);
	D2RL_PROBE_SERVICE(PluginData, PluginData, CheckPluginData);
	D2RL_PROBE_SERVICE(World, World, CheckWorld);
	D2RL_PROBE_SERVICE(Sound, Sound, CheckSounds);
	D2RL_PROBE_SERVICE(GameFunction, GameFunction, CheckGameFunctions);
	D2RL_PROBE_SERVICE(Graphics, Graphics, CheckGraphics);
}

// The first byte count is the frozen table size in abi/0.5.0.json. Read the fields by their declared types.
template <size_t PreviousSize, typename Service, typename... Functions>
static auto HasTail(const PluginContext* context, Functions Service::*... slots) noexcept -> bool {
	static_assert((std::is_function_v<std::remove_pointer_t<Functions>> && ...));
	constexpr size_t Required = PreviousSize + (sizeof(Functions) + ...);
	static_assert(Required <= sizeof(Service));
	const Service* table = nullptr;
	if (context->QueryService(&table) != ServiceQueryResult::Success) return false;
	if (!table || table->serviceSize < Required) return false;
	if (table->serviceVersion != Service::AbiVersion) return false;
	return ((table->*slots != nullptr) && ...);
}

static auto CheckCombatListeners(const PluginContext* context) noexcept -> const char* {
	using namespace Combat;
	const CombatService* service = nullptr;
	if (context->QueryService(&service) != ServiceQueryResult::Success) return "Missing Combat service";
	if (!HasCombatServiceField(service, CombatServiceRegisterMissileCollisionListenerFieldEnd)) return "Short Combat service";

	const TimedStateListener listener { .structSize = sizeof(listener), .flags = ListenerSelectCurse, .stateId = AnyState, .callback = IgnoreEvent<TimedStateEvent> };
	if (!RegisterAndRemove(context, listener, service->registerTimedStateListener, service->unregisterListener)) return "Curse listener registration or removal failed";
	auto cold   = listener;
	cold.flags |= ListenerIncludeCold;
	if (!RegisterAndRemove(context, cold, service->registerTimedStateListener, service->unregisterListener)) return "Cold and curse listener registration or removal failed";
	const MitigationListener mitigation { .structSize = sizeof(mitigation), .flags = ListenerResistanceFloor, .callback = IgnoreEvent<MitigationEvent> };
	if (!RegisterAndRemove(context, mitigation, service->registerMitigationListener, service->unregisterListener)) return "Resistance floor listener registration or removal failed";
	const LifeTickListener credit { .structSize = sizeof(credit), .flags = ListenerSelectLifeTickCredit, .callback = IgnoreEvent<LifeTickEvent> };
	if (!RegisterAndRemove(context, credit, service->registerLifeTickListener, service->unregisterListener)) return "Life tick credit listener registration or removal failed";
	const MissileCollisionListener collision { .structSize = sizeof(collision), .callback = IgnoreEvent<MissileCollisionEvent> };
	if (!RegisterAndRemove(context, collision, service->registerMissileCollisionListener, service->unregisterListener)) return "Missile collision listener registration or removal failed";
	return nullptr;
}

static auto CheckGameplayTails(const PluginContext* context) noexcept -> const char* {
	using C = CombatService;
	if (!HasTail<72>(context,
			&C::registerHitRollListener,
			&C::registerDamageBuildListener,
			&C::registerMitigationListener,
			&C::registerHitListener,
			&C::registerHitResultListener,
			&C::getEffectiveResistance,
			&C::applyDamage,
			&C::registerLifeTickListener,
			&C::registerUnitDeathListener,
			&C::registerUnitKilledListener,
			&C::registerTimedStateEndListener,
			&C::applyTimedState,
			&C::endTimedState,
			&C::setTimedStateExpiry,
			&C::setTimedStateStat,
			&C::registerAuraTickListener,
			&C::startAura,
			&C::stopAura,
			&C::registerSkillUseListener,
			&C::registerSkillStartListener,
			&C::registerSkillDoListener,
			&C::registerSkillResultListener,
			&C::castSkill,
			&C::getSkillCooldown,
			&C::setSkillCooldown,
			&C::registerSkillCooldownListener,
			&C::registerActiveSkillListener,
			&C::setActiveSkill,
			&C::changeSkillRank,
			&C::registerMissileCreateListener,
			&C::createMissile,
			&C::registerMissileCollisionListener,
			&C::createMissileWithOverrides))
		return "Combat";
	if (const auto* failure = CheckCombatListeners(context)) return failure;

	using E = EncounterService;
	if (!HasTail<32>(context,
			&E::registerHeraldListener,
			&E::registerBossListener,
			&E::registerMonsterAuraListener,
			&E::unregisterListener,
			&E::registerMonsterSentListener,
			&E::registerMonsterTargetListener,
			&E::registerMonsterSpawnListener,
			&E::registerMonsterSpawnedListener,
			&E::addMonsterModifier,
			&E::spawnMonster,
			&E::summonPet,
			&E::setPrimeEvil))
		return "Encounter";

	using G = GameRuleService;
	if (!HasTail<64>(context, &G::unregisterTownLevel, &G::getGameRule, &G::isTownLevel, &G::getActTown)) return "GameRule";

	using S = StatService;
	if (!HasTail<48>(context,
			&S::readStat,
			&S::readVitals,
			&S::forEachStat,
			&S::refreshStat,
			&S::setStat,
			&S::addStat,
			&S::hasState,
			&S::forEachState,
			&S::getStateInfo,
			&S::readStateStat,
			&S::forEachStatList,
			&S::readListStat,
			&S::forEachListStat))
		return "Stat";
	return nullptr;
}

static auto CheckItemTails(const PluginContext* context) noexcept -> const char* {
	using InventoryTable = InventoryService;
	if (!HasTail<120>(context,
			&InventoryTable::resendInventory,
			&InventoryTable::forEachItemOfUnit,
			&InventoryTable::getItemAtPlace,
			&InventoryTable::getContainerInfo,
			&InventoryTable::findPlacement,
			&InventoryTable::getWeaponState,
			&InventoryTable::getGoldLimits,
			&InventoryTable::getAdvancedStashEntry,
			&InventoryTable::forEachAdvancedStashEntry,
			&InventoryTable::getAdvancedStashClass,
			&InventoryTable::requestItemMove))
		return "Inventory";

	using I = ItemService;
	if (!HasTail<120>(context,
			&I::getItemInfoForUnit,
			&I::isItemOfType,
			&I::isItemClassOfType,
			&I::getItemName,
			&I::getItemTooltipForUnit,
			&I::forEachSocketedItem,
			&I::getItemRequirements,
			&I::getAllowedBodyLocations,
			&I::withdrawAdvancedStashItem,
			&I::refreshVendorStock))
		return "Item";

	const ItemService* items = nullptr;
	if (context->QueryService(&items) != ServiceQueryResult::Success) return "Missing Item service";
	if (!HasItemServiceCapability(items, Items::ItemServiceCapability::HostGoldPickup)) return "Missing host gold pickup capability";
	if (!HasItemServiceField(items, ItemServiceGroundPickupFieldEnd) || items->pickUpGroundItem == nullptr) return "Missing ground pickup operation";

	using E = ItemInteractionService;
	if (!HasTail<32>(context,
			&E::registerAutoPickupListener,
			&E::registerItemChangeListener,
			&E::registerItemUseListener,
			&E::registerItemRequirementListener,
			&E::registerItemGenerationListener,
			&E::registerDurabilityLossListener,
			&E::registerCubeListener,
			&E::registerCubeOutputListener,
			&E::registerVendorPriceListener))
		return "ItemInteraction";
	return nullptr;
}

static auto CheckTooltipEditor(const PluginContext* context) noexcept -> const char* {
	using namespace SharedEvents;
	const SharedEventService* service = nullptr;
	if (context->QueryService(&service) != ServiceQueryResult::Success) return "Missing SharedEvent service";
	if (!HasSharedEventServiceField(service, SharedEventServiceItemTooltipEditFieldEnd)) return "Short SharedEvent service";
	constexpr auto                flags = ItemTooltipEditIncludeNamedParts | ItemTooltipEditIncludePreviews;
	const ItemTooltipEditListener editor { .structSize = sizeof(editor), .flags = flags, .callback = IgnoreEvent<ItemTooltipEditEvent> };
	if (!RegisterAndRemove(context, editor, service->registerItemTooltipEditListener, service->unregisterItemTooltipEditListener)) return "Preview editor registration or removal failed";
	return nullptr;
}

static auto CheckUiTails(const PluginContext* context) noexcept -> const char* {
	using I = InputService;
	if (!HasTail<48>(context,
			&I::getInputState,
			&I::getControllerState,
			&I::getControllerInfo,
			&I::getInputMode,
			&I::registerInputModeListener,
			&I::registerInputListener,
			&I::getControllerSkill,
			&I::registerWorldActionListener,
			&I::startWorldAction,
			&I::beginTextSession,
			&I::endTextSession,
			&I::setTextSessionRect,
			&I::getClipboardText,
			&I::setClipboardText,
			&I::getGameWindowInfo,
			&I::registerWindowListener,
			&I::unregisterListener,
			&I::setCubeTransmuteRepeat))
		return "Input";

	using L = LocalizationService;
	if (!HasTail<24>(context, &L::getStringId, &L::getLanguage, &L::registerLanguageListener, &L::unregisterLanguageListener)) return "Localization";

	using O = OverlayService;
	if (!HasTail<88>(context,
			&O::registerFrameListener,
			&O::unregisterListener,
			&O::createImage,
			&O::loadImage,
			&O::updateImage,
			&O::releaseImage,
			&O::drawImage,
			&O::drawTriangles,
			&O::drawPolyline,
			&O::drawCircle,
			&O::drawFilledCircle,
			&O::createFont,
			&O::releaseFont,
			&O::drawStyledText,
			&O::measureStyledText,
			&O::getProfileTextStyle,
			&O::getViewInfo,
			&O::registerViewChangedListener,
			&O::unitToScreen,
			&O::worldToScreen,
			&O::screenToWorld,
			&O::getAutomapInfo,
			&O::worldToAutomap))
		return "Overlay";

	using P = PanelService;
	if (!HasTail<96>(context,
			&P::getUiState,
			&P::getContainerView,
			&P::registerUiStateListener,
			&P::unregisterUiStateListener,
			&P::openStockPanel,
			&P::closeStockPanel,
			&P::registerNpcMenuEntry,
			&P::unregisterNpcMenuEntry))
		return "Panel";

	using S = SharedEventService;
	if (!HasTail<72>(context,
			&S::registerInteractCandidateListener,
			&S::unregisterInteractCandidateListener,
			&S::registerHoverDisplayListener,
			&S::unregisterHoverDisplayListener,
			&S::registerSkillTooltipListener,
			&S::unregisterSkillTooltipListener,
			&S::registerItemTooltipStatListener,
			&S::unregisterItemTooltipStatListener))
		return "SharedEvent";
	if (const auto* failure = CheckTooltipEditor(context)) return failure;

	using W = WidgetService;
	if (!HasTail<216>(context,
			&W::getUiFocus,
			&W::registerUiFocusListener,
			&W::unregisterUiFocusListener,
			&W::getWidgetInfo,
			&W::forEachChildWidget,
			&W::getWidgetLayoutRect,
			&W::uiToOverlayPoint,
			&W::overlayToUiPoint,
			&W::setButtonFrame,
			&W::getTabSelection,
			&W::setTabSelection,
			&W::addChildLayout,
			&W::removeChildLayout,
			&W::getSliderRange,
			&W::getDropdownItemCount,
			&W::clearFocus,
			&W::getGlyphText,
			&W::setActionPrompt,
			&W::getAttributeBallState,
			&W::setImageColor,
			&W::resetImageColor))
		return "Widget";
	return nullptr;
}

static auto CheckRuntimeTails(const PluginContext* context) noexcept -> const char* {
	using D = DataTableService;
	if (!HasTail<40>(context,
			&D::getUnitBank,
			&D::findRowByName,
			&D::getColumnInfo,
			&D::readColumn,
			&D::getInventoryRecordId,
			&D::registerTableEditListener,
			&D::unregisterTableEditListener,
			&D::writeColumn))
		return "DataTable";
	using F = DiagnosticsService;
	if (!HasTail<32>(context, &F::getFunctionInfo, &F::forEachReplacedFunction, &F::getGameImageInfo)) return "Diagnostics";
	using L = LifecycleService;
	if (!HasTail<72>(context,
			&L::registerHostGameListener,
			&L::registerHostPlayerListener,
			&L::unregisterListener,
			&L::registerStartupListener,
			&L::registerUnitAppearedListener,
			&L::registerUnitRemovedListener,
			&L::registerMonsterDropListener,
			&L::registerPlayerResurrectedListener,
			&L::registerPluginLoadCompleteListener))
		return "Lifecycle";
	using M = MutationService;
	if (!HasTail<72>(context, &M::stageFunctionWrap, &M::getFunctionWrapNext, &M::stageSiteHook, &M::revertTransaction)) return "Mutation";
	using N = NetworkService;
	if (!HasTail<144>(context, &N::wrapClientCommandSet, &N::wrapServerCommandSet, &N::wrapOutgoingClientCommandSet, &N::sendClientCommand)) return "Network";
	using P = PluginCommunicationService;
	if (!HasTail<56>(context, &P::forEachPlugin, &P::forEachPluginLoadResult)) return "PluginCommunication";
	using R = ResourceService;
	if (!HasTail<32>(context,
			&R::registerTableRows,
			&R::unregisterTableRows,
			&R::registerJsonEntries,
			&R::unregisterJsonEntries,
			&R::openGameFile,
			&R::getGameFileSize,
			&R::readGameFile,
			&R::closeGameFile,
			&R::gameFileExists))
		return "Resource";
	using T = ThreadService;
	if (!HasTail<24>(context, &T::registerHostFrameCallback, &T::registerClientUpdateCallback, &T::unregisterCallback, &T::runOnGameThreadAfter, &T::runOnUiThreadAfter)) return "Thread";
	return nullptr;
}

static auto CheckTails(const PluginContext* context) noexcept -> const char* {
	if (const auto* failure = CheckRuntimeTails(context)) return failure;
	if (const auto* failure = CheckGameplayTails(context)) return failure;
	if (const auto* failure = CheckItemTails(context)) return failure;
	if (const auto* failure = CheckUiTails(context)) return failure;
	const ChatCommandService* chat = nullptr;
	if (context->QueryService(&chat) != ServiceQueryResult::Success) return "ChatCommand";
	if (!chat || chat->serviceSize < sizeof(ChatCommandService)) return "Short ChatCommand";
	if (chat->serviceVersion != ChatCommandService::AbiVersion) return "Wrong ChatCommand version";
	if (!chat->sendChatLine || !chat->showUnitSpeech) return "Missing host chat operation";
	constexpr auto Refused = ChatCommands::Result::NotAuthoritative;
	if (chat->sendChatLine(context, nullptr) != Refused) return "sendChatLine before game start";
	return chat->showUnitSpeech(context, InvalidUnitHandle, nullptr) == Refused ? nullptr : "showUnitSpeech before game start";
}

static auto CheckApiTail(const PluginContext* context) noexcept -> const char* {
	const PluginApi* api = context->GetApi();
	if (!HasPluginApiField(api, PluginApiGetLoaderSettingFieldEnd)) return "Short PluginApi";
	if (!api->getStoragePath || !api->getLoaderSetting) return "Missing path or loader settings operation";
	if (!api->writeConfigValue || !api->readConfigValue) return "Missing config value operation";
	uint32_t required = 0;
	if (api->getStoragePath(context, Storage::Kind::Cache, nullptr, 0, &required) != Storage::Result::BufferTooSmall) return "Cache path size query failed";
	if (required < 2) return "Empty cache path";
	constexpr auto Integer = Config::ValueType::Integer;
	Config::Value  value { .structSize = Config::ValueSize, .integer = 142 };
	if (api->writeConfigValue(context, "probeValue", Integer, &value) != Config::Result::Success) return "Typed config write failed";
	value.integer = 0;
	if (api->readConfigValue(context, "probeValue", Integer, &value) != Config::Result::Success) return "Typed config read failed";
	if (value.integer != 142) return "Unexpected typed value";
	if (api->getLoaderSetting(context, "probe.unknown", Integer, &value) != Config::Result::NotFound) return "Unknown loader setting";
	const Config::ConfigChangedListener listener { .structSize = sizeof(listener), .callback = IgnoreEvent<const Config::ConfigChangedEvent> };
	return RegisterAndRemove(context, listener, api->registerConfigChangedListener, api->unregisterConfigChangedListener) ? nullptr : "Config listener registration or removal failed";
}

static auto CheckLists(const PluginContext* context, const PluginCommunicationService& service) noexcept -> bool {
	using namespace PluginCommunication;
	if (!service.forEachPlugin || !service.forEachPluginLoadResult) return false;
	uint32_t count = 0;
	if (service.forEachPlugin(context, nullptr, nullptr, &count) != Result::Success) return false;
	if (count == 0) return false;
	const auto live   = count;
	const auto result = service.forEachPluginLoadResult(context, nullptr, nullptr, &count);
	return result == Result::NotReady && count == live;
}

static void CheckPublication(const PluginContext* context) noexcept {
	using namespace PluginCommunication;
	const PluginCommunicationService* service = nullptr;
	if (context->QueryService(&service) != ServiceQueryResult::Success) return;
	if (!HasPluginCommunicationServiceField(service, PluginCommunicationServiceForEachPluginLoadResultFieldEnd)) return;
	if (!service->publishService || !service->releaseService) return;
	static constexpr uint32_t   Marker = 142;
	const PublishServiceRequest request { .structSize = sizeof(request), .name = "release-probe", .serviceVersion = 1, .tableSize = sizeof(Marker), .table = &Marker };
	const auto                  published = service->publishService(context, &request);
	ReportCheck("PublishService", published == Result::Success, "Could not publish the probe table");
	const auto invalid = service->releaseService(context, InvalidServiceHandle);
	ReportCheck("ReleaseInvalid", invalid == Result::InvalidArgument, "Invalid acquisition handle was not rejected");
	ReportCheck("PluginLists", CheckLists(context, *service), "Expected live plugins and no final results during load");
}

static auto CheckNotice(const PluginContext* context) noexcept -> bool {
	const LifecycleService* service = nullptr;
	if (context->QueryService(&service) != ServiceQueryResult::Success) return false;
	if (!HasLifecycleServiceField(service, LifecycleServiceRegisterPluginLoadCompleteListenerFieldEnd)) return false;
	const Lifecycle::PluginLoadCompleteListener listener { .structSize = sizeof(listener), .callback = IgnoreEvent<const Lifecycle::PluginLoadCompleteEvent> };
	return RegisterAndRemove(context, listener, service->registerPluginLoadCompleteListener, service->unregisterListener);
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const PluginContext* context) noexcept -> bool {
	if (CheckContext(context)) {
		CheckServices(context);
		CheckAddedServices(context);
		const auto* tail = CheckTails(context);
		ReportCheck("ServiceTails", tail == nullptr, tail);
		const auto* api = CheckApiTail(context);
		ReportCheck("PluginApiTail", api == nullptr, api);
		CheckPublication(context);
		ReportCheck("LoadNotice", CheckNotice(context), "Load notice registration or removal failed");
	}
	ReportEnd();
	return true;
}
