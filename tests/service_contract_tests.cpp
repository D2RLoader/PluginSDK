#include <D2RLPlugin/api.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <type_traits>
#include <utility>

static_assert(offsetof(D2RL::PluginApi, queryService) == 216);
static_assert(D2RL::PluginApiSize == 224);
static_assert(offsetof(D2RL::PluginApi, getStoragePath) == 224 && D2RL::PluginApiGetStoragePathFieldEnd == 232);
static_assert(offsetof(D2RL::PluginApi, readConfigValue) == 232 && D2RL::PluginApiReadConfigValueFieldEnd == 240);
static_assert(offsetof(D2RL::PluginApi, writeConfigValue) == 240 && D2RL::PluginApiWriteConfigValueFieldEnd == 248);
static_assert(offsetof(D2RL::PluginApi, registerConfigChangedListener) == 248 && D2RL::PluginApiRegisterConfigChangedListenerFieldEnd == 256);
static_assert(offsetof(D2RL::PluginApi, unregisterConfigChangedListener) == 256 && D2RL::PluginApiUnregisterConfigChangedListenerFieldEnd == 264);
static_assert(offsetof(D2RL::PluginApi, getLoaderSetting) == 264 && D2RL::PluginApiGetLoaderSettingFieldEnd == 272);
static_assert(D2RL::PluginApiFullSize == 272);

static_assert(sizeof(D2RL::Config::Value) == 48 && alignof(D2RL::Config::Value) == 8);
static_assert(offsetof(D2RL::Config::Value, structSize) == 0);
static_assert(offsetof(D2RL::Config::Value, reserved0) == 4);
static_assert(offsetof(D2RL::Config::Value, integer) == 8);
static_assert(offsetof(D2RL::Config::Value, number) == 16);
static_assert(offsetof(D2RL::Config::Value, boolean) == 24);
static_assert(offsetof(D2RL::Config::Value, textSize) == 28);
static_assert(offsetof(D2RL::Config::Value, text) == 32);
static_assert(offsetof(D2RL::Config::Value, reserved) == 40);
static_assert(sizeof(D2RL::Config::ConfigChangedEvent) == 12 && alignof(D2RL::Config::ConfigChangedEvent) == 4);
static_assert(offsetof(D2RL::Config::ConfigChangedEvent, structSize) == 0);
static_assert(offsetof(D2RL::Config::ConfigChangedEvent, flags) == 4);
static_assert(offsetof(D2RL::Config::ConfigChangedEvent, cause) == 8);
static_assert(sizeof(D2RL::Config::ConfigChangedListener) == 32 && alignof(D2RL::Config::ConfigChangedListener) == 8);
static_assert(offsetof(D2RL::Config::ConfigChangedListener, structSize) == 0);
static_assert(offsetof(D2RL::Config::ConfigChangedListener, flags) == 4);
static_assert(offsetof(D2RL::Config::ConfigChangedListener, priority) == 8);
static_assert(offsetof(D2RL::Config::ConfigChangedListener, reserved) == 12);
static_assert(offsetof(D2RL::Config::ConfigChangedListener, callback) == 16);
static_assert(offsetof(D2RL::Config::ConfigChangedListener, userData) == 24);
static_assert(sizeof(D2RL::Config::ListenerHandle) == 8 && D2RL::Config::InvalidHandle == 0);

static_assert(static_cast<uint32_t>(D2RL::Storage::Kind::PluginData) == 1);
static_assert(static_cast<uint32_t>(D2RL::Storage::Kind::Cache) == 2);
static_assert(static_cast<uint32_t>(D2RL::Storage::Kind::SaveFolder) == 3);
static_assert(static_cast<uint32_t>(D2RL::Storage::Result::Success) == 0);
static_assert(static_cast<uint32_t>(D2RL::Storage::Result::InvalidArgument) == 1);
static_assert(static_cast<uint32_t>(D2RL::Storage::Result::BufferTooSmall) == 2);
static_assert(static_cast<uint32_t>(D2RL::Storage::Result::Unavailable) == 3);
static_assert(static_cast<uint32_t>(D2RL::Storage::Result::OwnerInactive) == 4);
static_assert(static_cast<uint32_t>(D2RL::Storage::Result::CallbackFault) == 5);
static_assert(static_cast<uint32_t>(D2RL::Config::ValueType::Bool) == 1);
static_assert(static_cast<uint32_t>(D2RL::Config::ValueType::Integer) == 2);
static_assert(static_cast<uint32_t>(D2RL::Config::ValueType::Number) == 3);
static_assert(static_cast<uint32_t>(D2RL::Config::ValueType::Text) == 4);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::Success) == 0);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::InvalidArgument) == 1);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::NotFound) == 2);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::TypeMismatch) == 3);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::BufferTooSmall) == 4);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::Unavailable) == 5);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::OwnerInactive) == 6);
static_assert(static_cast<uint32_t>(D2RL::Config::Result::CallbackFault) == 7);
static_assert(static_cast<uint32_t>(D2RL::Config::ConfigChangedCause::Write) == 1);
static_assert(static_cast<uint32_t>(D2RL::Config::ConfigChangedCause::External) == 2);

// Service IDs and field layouts shared with plugin DLLs.
static_assert(sizeof(D2RL::ChatCommandService) == 56);
static_assert(alignof(D2RL::ChatCommandService) == 8);
static_assert(static_cast<uint32_t>(D2RL::ChatCommandService::Id) == 22);
static_assert(D2RL::ChatCommandService::AbiVersion == 1);
static_assert(offsetof(D2RL::ChatCommandService, serviceSize) == 0);
static_assert(offsetof(D2RL::ChatCommandService, serviceVersion) == 4);
static_assert(offsetof(D2RL::ChatCommandService, registerCommand) == 8);
static_assert(offsetof(D2RL::ChatCommandService, unregisterCommand) == 16);
static_assert(offsetof(D2RL::ChatCommandService, reply) == 24);
static_assert(D2RL::ChatCommandServiceRequiredSize == 32);
static_assert(offsetof(D2RL::ChatCommandService, postLocalLine) == 32);
static_assert(D2RL::ChatCommandServicePostLocalLineFieldEnd == 40);
static_assert(offsetof(D2RL::ChatCommandService, sendChatLine) == 40);
static_assert(D2RL::ChatCommandServiceSendChatLineFieldEnd == 48);
static_assert(offsetof(D2RL::ChatCommandService, showUnitSpeech) == 48);
static_assert(D2RL::ChatCommandServiceShowUnitSpeechFieldEnd == 56);
static_assert(static_cast<uint32_t>(D2RL::ChatCommands::Result::NotFound) == 4);
static_assert(static_cast<uint32_t>(D2RL::ChatCommands::Result::OwnerMismatch) == 6);
static_assert(static_cast<uint32_t>(D2RL::ChatCommands::Result::Busy) == 7);
static_assert(static_cast<uint32_t>(D2RL::ChatCommands::Result::WrongThread) == 8);
static_assert(static_cast<uint32_t>(D2RL::ChatCommands::Result::NotAuthoritative) == 9);
static_assert(static_cast<uint32_t>(D2RL::ChatCommands::Result::StaleHandle) == 10);
static_assert(sizeof(D2RL::ChatCommands::ChatLineDescriptor) == 48);
static_assert(D2RL::ChatCommands::ChatLineDescriptorRequiredSize == 41);
static_assert(sizeof(D2RL::ChatCommands::UnitSpeechDescriptor) == 16);
static_assert(D2RL::ChatCommands::UnitSpeechDescriptorRequiredSize == 16);

static_assert(sizeof(D2RL::CustomTableService) == 40);
static_assert(alignof(D2RL::CustomTableService) == 8);
static_assert(static_cast<uint32_t>(D2RL::CustomTableService::Id) == 3);
static_assert(D2RL::CustomTableService::AbiVersion == 1);
static_assert(offsetof(D2RL::CustomTableService, serviceSize) == 0);
static_assert(offsetof(D2RL::CustomTableService, serviceVersion) == 4);
static_assert(offsetof(D2RL::CustomTableService, registerTable) == 8);
static_assert(offsetof(D2RL::CustomTableService, unregisterTable) == 16);
static_assert(offsetof(D2RL::CustomTableService, getTableInfo) == 24);
static_assert(offsetof(D2RL::CustomTableService, copyRows) == 32);
static_assert(D2RL::CustomTableServiceRequiredSize == 40);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Ascii) == 1);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Byte) == 2);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Word) == 3);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Dword) == 4);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Int8) == 5);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Int16) == 6);
static_assert(static_cast<uint32_t>(D2RL::CustomTables::ColumnType::Int32) == 7);

static_assert(sizeof(D2RL::DataTableService) == 104);
static_assert(alignof(D2RL::DataTableService) == 8);
static_assert(static_cast<uint32_t>(D2RL::DataTableService::Id) == 8);
static_assert(D2RL::DataTableService::AbiVersion == 1);
static_assert(offsetof(D2RL::DataTableService, serviceSize) == 0);
static_assert(offsetof(D2RL::DataTableService, serviceVersion) == 4);
static_assert(offsetof(D2RL::DataTableService, getTable) == 8);
static_assert(offsetof(D2RL::DataTableService, getRow) == 16);
static_assert(offsetof(D2RL::DataTableService, findRowById) == 24);
static_assert(offsetof(D2RL::DataTableService, findRowByCode) == 32);
static_assert(D2RL::DataTableServiceRequiredSize == 40);

static_assert(D2RL::DataTableServiceSize == 104);
static_assert(offsetof(D2RL::DataTableService, getUnitBank) == 40 && D2RL::DataTableServiceGetUnitBankFieldEnd == 48);
static_assert(offsetof(D2RL::DataTableService, findRowByName) == 48 && D2RL::DataTableServiceFindRowByNameFieldEnd == 56);
static_assert(offsetof(D2RL::DataTableService, getColumnInfo) == 56 && D2RL::DataTableServiceGetColumnInfoFieldEnd == 64);
static_assert(offsetof(D2RL::DataTableService, readColumn) == 64 && D2RL::DataTableServiceReadColumnFieldEnd == 72);
static_assert(offsetof(D2RL::DataTableService, getInventoryRecordId) == 72 && D2RL::DataTableServiceGetInventoryRecordIdFieldEnd == 80);
static_assert(offsetof(D2RL::DataTableService, registerTableEditListener) == 80 && D2RL::DataTableServiceRegisterTableEditListenerFieldEnd == 88);
static_assert(offsetof(D2RL::DataTableService, unregisterTableEditListener) == 88 && D2RL::DataTableServiceUnregisterTableEditListenerFieldEnd == 96);
static_assert(offsetof(D2RL::DataTableService, writeColumn) == 96 && D2RL::DataTableServiceWriteColumnFieldEnd == 104);
static_assert(static_cast<uint32_t>(D2RL::DataTables::Result::WrongThread) == 11);
static_assert(static_cast<uint32_t>(D2RL::DataTables::Result::TypeMismatch) == 12);
static_assert(static_cast<uint32_t>(D2RL::DataTables::Result::OutOfRange) == 13);
static_assert(static_cast<uint32_t>(D2RL::DataTables::Result::OutsideCallback) == 14);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::Sounds) == 77);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::SoundEnviron) == 78);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::Gamble) == 79);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::ObjPreset) == 80);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::ObjMode) == 81);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::LvlSub) == 82);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::AutoMap) == 83);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::PlrType) == 84);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::RareAffixes) == 85);
static_assert(static_cast<uint32_t>(D2RL::DataTables::TableId::CustomNpcs) == 86);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Int8) == 1);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::UInt8) == 2);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Int16) == 3);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::UInt16) == 4);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Int32) == 5);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::UInt32) == 6);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Ascii) == 7);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Code) == 8);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Bit) == 9);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Link8) == 10);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Link16) == 11);
static_assert(static_cast<uint32_t>(D2RL::DataTables::ColumnType::Link32) == 12);
static_assert(static_cast<uint32_t>(D2RL::DataTables::InventoryPage::Inventory) == 0);
static_assert(static_cast<uint32_t>(D2RL::DataTables::InventoryPage::Equip) == 1);
static_assert(static_cast<uint32_t>(D2RL::DataTables::InventoryPage::Trade) == 2);
static_assert(static_cast<uint32_t>(D2RL::DataTables::InventoryPage::Cube) == 3);
static_assert(static_cast<uint32_t>(D2RL::DataTables::InventoryPage::Stash) == 4);
static_assert(sizeof(D2RL::DataTables::ColumnInfo) == 36);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, tableId) == 8);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, type) == 12);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, offset) == 16);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, size) == 20);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, bitIndex) == 24);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, linkTableId) == 28);
static_assert(offsetof(D2RL::DataTables::ColumnInfo, reserved) == 32);
static_assert(sizeof(D2RL::DataTables::ColumnValue) == 40);
static_assert(offsetof(D2RL::DataTables::ColumnValue, type) == 4);
static_assert(offsetof(D2RL::DataTables::ColumnValue, integer) == 8);
static_assert(offsetof(D2RL::DataTables::ColumnValue, code) == 16);
static_assert(offsetof(D2RL::DataTables::ColumnValue, textSize) == 20);
static_assert(offsetof(D2RL::DataTables::ColumnValue, text) == 24);
static_assert(offsetof(D2RL::DataTables::ColumnValue, reserved) == 32);
static_assert(sizeof(D2RL::DataTables::TableEditEvent) == 16);
static_assert(offsetof(D2RL::DataTables::TableEditEvent, revision) == 8);
static_assert(sizeof(D2RL::DataTables::TableEditListener) == 32);
static_assert(offsetof(D2RL::DataTables::TableEditListener, priority) == 8);
static_assert(offsetof(D2RL::DataTables::TableEditListener, callback) == 16);
static_assert(offsetof(D2RL::DataTables::TableEditListener, userData) == 24);

static_assert(sizeof(D2RL::DiagnosticsService) == 56);
static_assert(alignof(D2RL::DiagnosticsService) == 8);
static_assert(static_cast<uint32_t>(D2RL::DiagnosticsService::Id) == 10);
static_assert(D2RL::DiagnosticsService::AbiVersion == 1);
static_assert(offsetof(D2RL::DiagnosticsService, serviceSize) == 0);
static_assert(offsetof(D2RL::DiagnosticsService, serviceVersion) == 4);
static_assert(offsetof(D2RL::DiagnosticsService, queryHookStatus) == 8);
static_assert(offsetof(D2RL::DiagnosticsService, enumerateModificationRanges) == 16);
static_assert(D2RL::DiagnosticsServiceRequiredSize == 16);
static_assert(D2RL::DiagnosticsServiceEnumerateModificationRangesFieldEnd == 24);
static_assert(offsetof(D2RL::DiagnosticsService, enumerateTrackedModifications) == 24);
static_assert(D2RL::DiagnosticsServiceEnumerateTrackedModificationsFieldEnd == 32);
static_assert(offsetof(D2RL::DiagnosticsService, getFunctionInfo) == 32);
static_assert(D2RL::DiagnosticsServiceGetFunctionInfoFieldEnd == 40);
static_assert(offsetof(D2RL::DiagnosticsService, forEachReplacedFunction) == 40);
static_assert(D2RL::DiagnosticsServiceForEachReplacedFunctionFieldEnd == 48);
static_assert(offsetof(D2RL::DiagnosticsService, getGameImageInfo) == 48);
static_assert(D2RL::DiagnosticsServiceGetGameImageInfoFieldEnd == 56);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::Result::BufferTooSmall) == 5);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::CallThroughState::Unknown) == 0);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::CallThroughState::No) == 1);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::CallThroughState::Yes) == 2);
static_assert(sizeof(D2RL::Diagnostics::ModificationRange) == 96);
static_assert(alignof(D2RL::Diagnostics::ModificationRange) == 8);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, structSize) == 0);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, flags) == 4);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, rva) == 8);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, size) == 16);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, state) == 20);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, kind) == 24);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, callThrough) == 28);
static_assert(offsetof(D2RL::Diagnostics::ModificationRange, ownerPluginId) == 32);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::Result::NotFound) == 6);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::ModificationState::ReplacedByLoader) == 3);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::ModificationState::ChangedByLoader) == 4);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::ModificationKind::SiteHook) == 4);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::ModificationKind::LoaderPatch) == 5);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::ModificationKind::LoaderReplacement) == 6);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::FunctionFlags::Wrappable) == 1);
static_assert(static_cast<uint32_t>(D2RL::Diagnostics::FunctionFlags::HasLoaderPatches) == 2);
static_assert(static_cast<uint32_t>(D2RL::FunctionKind::Unknown) == 0);
static_assert(static_cast<uint32_t>(D2RL::FunctionKind::Native) == 1);
static_assert(static_cast<uint32_t>(D2RL::FunctionKind::NativePatched) == 2);
static_assert(static_cast<uint32_t>(D2RL::FunctionKind::ReplacedCallable) == 3);
static_assert(static_cast<uint32_t>(D2RL::FunctionKind::Replaced) == 4);
static_assert(static_cast<uint32_t>(D2RL::FunctionKind::Redirected) == 5);
static_assert(sizeof(D2RL::Diagnostics::HookStatus) == 112);
static_assert(D2RL::Diagnostics::HookStatusRequiredSize == 96);
static_assert(offsetof(D2RL::Diagnostics::HookStatus, ownerPluginId) == 32);
static_assert(offsetof(D2RL::Diagnostics::HookStatus, functionStartRva) == 96);
static_assert(offsetof(D2RL::Diagnostics::HookStatus, functionKind) == 104);
static_assert(offsetof(D2RL::Diagnostics::HookStatus, reserved) == 108);
static_assert(sizeof(D2RL::Diagnostics::FunctionInfo) == 48);
static_assert(alignof(D2RL::Diagnostics::FunctionInfo) == 8);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, structSize) == 0);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, flags) == 4);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, startRva) == 8);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, size) == 16);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, kind) == 20);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, activeAddress) == 24);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, exportOrdinal) == 32);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, revision) == 36);
static_assert(offsetof(D2RL::Diagnostics::FunctionInfo, name) == 40);
static_assert(D2RL::Diagnostics::FunctionInfoRequiredSize == 48);
static_assert(sizeof(D2RL::Diagnostics::GameImageInfo) == 72);
static_assert(alignof(D2RL::Diagnostics::GameImageInfo) == 8);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, structSize) == 0);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, flags) == 4);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, originalFileSize) == 8);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, peTimeDateStamp) == 16);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, reserved) == 20);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, sha256) == 24);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, buildVersion) == 56);
static_assert(offsetof(D2RL::Diagnostics::GameImageInfo, buildName) == 64);
static_assert(D2RL::Diagnostics::GameImageInfoRequiredSize == 72);

static_assert(sizeof(D2RL::EncounterService) == 128);
static_assert(D2RL::EncounterServiceSummonPetFieldEnd == 120);
static_assert(offsetof(D2RL::EncounterService, setPrimeEvil) == 120);
static_assert(D2RL::EncounterServiceSetPrimeEvilFieldEnd == 128);
static_assert(std::is_same_v<decltype(D2RL::EncounterService::setPrimeEvil), D2RL::Encounters::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::UnitHandle, bool) noexcept>);
static_assert(sizeof(D2RL::Encounters::SummonPetRequest) == 32);
static_assert(D2RL::EncounterServiceSpawnMonsterFieldEnd == 112);
static_assert(sizeof(D2RL::Encounters::SpawnMonsterRequest) == 56);
static_assert(alignof(D2RL::EncounterService) == 8);
static_assert(static_cast<uint32_t>(D2RL::EncounterService::Id) == 18);
static_assert(D2RL::EncounterService::AbiVersion == 1);
static_assert(offsetof(D2RL::EncounterService, serviceSize) == 0);
static_assert(offsetof(D2RL::EncounterService, serviceVersion) == 4);
static_assert(offsetof(D2RL::EncounterService, registerProvider) == 8);
static_assert(offsetof(D2RL::EncounterService, unregisterProvider) == 16);
static_assert(offsetof(D2RL::EncounterService, runTestSpawn) == 24);
static_assert(D2RL::EncounterServiceRequiredSize == 32);
static_assert(D2RL::EncounterServiceRegisterHeraldListenerFieldEnd == 40);
static_assert(D2RL::EncounterServiceRegisterBossListenerFieldEnd == 48);
static_assert(D2RL::EncounterServiceRegisterMonsterAuraListenerFieldEnd == 56);
static_assert(D2RL::EncounterServiceUnregisterListenerFieldEnd == 64);
static_assert(D2RL::EncounterServiceRegisterMonsterSentListenerFieldEnd == 72);
static_assert(D2RL::EncounterServiceRegisterMonsterTargetListenerFieldEnd == 80);
static_assert(D2RL::EncounterServiceRegisterMonsterSpawnListenerFieldEnd == 88);
static_assert(D2RL::EncounterServiceRegisterMonsterSpawnedListenerFieldEnd == 96);
static_assert(D2RL::EncounterServiceAddMonsterModifierFieldEnd == 104);
static_assert(D2RL::Encounters::HeraldListenerRegistrationSize == 32);
static_assert(D2RL::Encounters::BossListenerRegistrationSize == 32);
static_assert(D2RL::Encounters::MonsterAuraListenerRegistrationSize == 32);
static_assert(D2RL::Encounters::MaxListenersPerPluginPerKind == 8);
static_assert(static_cast<uint32_t>(D2RL::Encounters::Result::LimitReached) == 13);
static_assert(D2RL::Encounters::AuraRequestRequiredSize == 64);
static_assert(D2RL::Encounters::AuraRequestSize == 72);
static_assert(D2RL::Encounters::AuraRequestSuperUniqueIdFieldEnd == 68);

static_assert(sizeof(D2RL::GameRuleService) == 96);
static_assert(D2RL::GameRuleServiceIsTownLevelFieldEnd == 88);
static_assert(D2RL::GameRuleServiceGetActTownFieldEnd == 96);
static_assert(static_cast<uint32_t>(D2RL::ServiceId::World) == 28);
static_assert(D2RL::WorldService::AbiVersion == 1);
static_assert(D2RL::WorldServiceFindFreeTileFieldEnd == 64);
static_assert(D2RL::WorldServiceRegisterLevelGeneratedListenerFieldEnd == 192);
static_assert(static_cast<uint32_t>(D2RL::World::Result::ActionFailed) == 18);
static_assert(alignof(D2RL::GameRuleService) == 8);
static_assert(static_cast<uint32_t>(D2RL::GameRuleService::Id) == 11);
static_assert(D2RL::GameRuleService::AbiVersion == 1);
static_assert(offsetof(D2RL::GameRuleService, serviceSize) == 0);
static_assert(offsetof(D2RL::GameRuleService, serviceVersion) == 4);
static_assert(offsetof(D2RL::GameRuleService, getMaxSockets) == 8);
static_assert(offsetof(D2RL::GameRuleService, getTotalMaxStack) == 16);
static_assert(offsetof(D2RL::GameRuleService, getRuntimeMaxSkillLevel) == 24);
static_assert(offsetof(D2RL::GameRuleService, canAllocateSkill) == 32);
static_assert(offsetof(D2RL::GameRuleService, registerTownLevel) == 40);
static_assert(offsetof(D2RL::GameRuleService, registerTownRule) == 48);
static_assert(offsetof(D2RL::GameRuleService, unregisterTownRule) == 56);
static_assert(offsetof(D2RL::GameRuleService, unregisterTownLevel) == 64);
static_assert(offsetof(D2RL::GameRuleService, getGameRule) == 72);
static_assert(D2RL::GameRuleServiceRequiredSize == 40);
static_assert(D2RL::GameRuleServiceSize == 96);
static_assert(D2RL::GameRuleServiceRegisterTownLevelFieldEnd == 48);
static_assert(D2RL::GameRuleServiceRegisterTownRuleFieldEnd == 56);
static_assert(D2RL::GameRuleServiceUnregisterTownRuleFieldEnd == 64);
static_assert(D2RL::GameRuleServiceUnregisterTownLevelFieldEnd == 72);
static_assert(D2RL::GameRuleServiceGetGameRuleFieldEnd == 80);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Result::CallbackFault) == 8);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Result::WrongThread) == 9);
static_assert(sizeof(D2RL::GameRules::Rule) == 4);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::HitChanceMinPercent) == 1);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::HitChanceMaxPercent) == 2);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::RunningBlockPercent) == 3);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::RunningDefensePercent) == 4);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::AvoidChanceMaxPercent) == 5);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::DodgeChanceMaxPercent) == 6);
static_assert(static_cast<uint32_t>(D2RL::GameRules::Rule::EvadeChanceMaxPercent) == 7);
static_assert(sizeof(D2RL::GameRules::TownRuleEvent) == 40);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, flags) == 4);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, game) == 8);
static_assert(std::is_same_v<decltype(D2RL::GameRules::TownRuleEvent::game), D2RL::Native::Game*>);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, player) == 16);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, sourceLevelId) == 24);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, act) == 28);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, defaultTown) == 32);
static_assert(offsetof(D2RL::GameRules::TownRuleEvent, town) == 36);
static_assert(sizeof(D2RL::GameRules::TownRule) == 32);
static_assert(offsetof(D2RL::GameRules::TownRule, priority) == 8);
static_assert(offsetof(D2RL::GameRules::TownRule, reserved) == 12);
static_assert(offsetof(D2RL::GameRules::TownRule, callback) == 16);
static_assert(offsetof(D2RL::GameRules::TownRule, userData) == 24);
static_assert(sizeof(D2RL::GameRules::TownRuleHandle) == 8);

static_assert(offsetof(D2RL::World::TreasureRollListenerRegistration, structSize) == 0);
static_assert(offsetof(D2RL::World::TreasureRollListenerRegistration, flags) == 4);
static_assert(offsetof(D2RL::World::TreasureRollListenerRegistration, priority) == 8);
static_assert(offsetof(D2RL::World::TreasureRollListenerRegistration, reserved) == 12);

static_assert(sizeof(D2RL::HttpService) == 24);
static_assert(alignof(D2RL::HttpService) == 8);
static_assert(static_cast<uint32_t>(D2RL::HttpService::Id) == 16);
static_assert(D2RL::HttpService::AbiVersion == 1);
static_assert(offsetof(D2RL::HttpService, serviceSize) == 0);
static_assert(offsetof(D2RL::HttpService, serviceVersion) == 4);
static_assert(offsetof(D2RL::HttpService, send) == 8);
static_assert(offsetof(D2RL::HttpService, cancel) == 16);
static_assert(D2RL::HttpServiceRequiredSize == 24);

static_assert(sizeof(D2RL::InputService) == 192);
static_assert(sizeof(D2RL::Input::CubeTransmuteRepeat) == 16);
static_assert(offsetof(D2RL::Input::CubeTransmuteRepeat, delayMs) == 8);
static_assert(offsetof(D2RL::Input::CubeTransmuteRepeat, intervalMs) == 12);
static_assert(offsetof(D2RL::InputService, setCubeTransmuteRepeat) == 184);
static_assert(D2RL::InputServiceSetCubeTransmuteRepeatFieldEnd == 192);
static_assert(alignof(D2RL::InputService) == 8);
static_assert(static_cast<uint32_t>(D2RL::InputService::Id) == 7);
static_assert(D2RL::InputService::AbiVersion == 1);
static_assert(offsetof(D2RL::InputService, serviceSize) == 0);
static_assert(offsetof(D2RL::InputService, serviceVersion) == 4);
static_assert(offsetof(D2RL::InputService, registerAction) == 8);
static_assert(offsetof(D2RL::InputService, unregisterAction) == 16);
static_assert(offsetof(D2RL::InputService, getBinding) == 24);
static_assert(offsetof(D2RL::InputService, registerKeyListener) == 32);
static_assert(offsetof(D2RL::InputService, unregisterKeyListener) == 40);
static_assert(D2RL::InputServiceRequiredSize == 32);
static_assert(D2RL::InputServiceRegisterKeyListenerFieldEnd == 40);
static_assert(D2RL::InputServiceUnregisterKeyListenerFieldEnd == 48);
static_assert(static_cast<uint32_t>(D2RL::Panels::PanelFlags::TextEntry) == 4);
static_assert(sizeof(D2RL::Input::KeyEvent) == 32);
static_assert(sizeof(D2RL::Input::KeyListenerRegistration) == 24);
static_assert(static_cast<uint32_t>(D2RL::Input::Result::CallbackFault) == 10);
static_assert(static_cast<uint32_t>(D2RL::Input::Result::WrongThread) == 11);
static_assert(static_cast<uint32_t>(D2RL::Input::Result::LimitReached) == 12);
static_assert(static_cast<uint32_t>(D2RL::Input::Result::BufferTooSmall) == 13);
static_assert(static_cast<uint32_t>(D2RL::Input::Modifier::Alt) == 3);
static_assert(static_cast<uint32_t>(D2RL::Input::Modifier::ShiftControlAlt) == 7);
static_assert(static_cast<uint32_t>(D2RL::Input::BindingSlot::Secondary) == 1);
static_assert(static_cast<uint32_t>(D2RL::Input::BindingSlot::Controller) == 2);
static_assert(static_cast<uint32_t>(D2RL::Input::Key::Quote) == 0xDE);
static_assert(static_cast<uint32_t>(D2RL::Input::Key::MouseForward) == 0x06);
static_assert(static_cast<uint32_t>(D2RL::Input::Key::WheelDown) == 0x101);
static_assert(offsetof(D2RL::Input::ActionEvent, binding) == 24);
static_assert(D2RL::Input::ActionEventRequiredSize == 32);
static_assert(offsetof(D2RL::Input::ActionEvent, device) == 32);
static_assert(sizeof(D2RL::Input::ActionEvent) == 40);
static_assert(offsetof(D2RL::Input::ActionRegistration, userData) == 56);
static_assert(D2RL::Input::ActionRegistrationRequiredSize == 64);
static_assert(D2RL::Input::ActionRegistrationControllerFieldEnd == 72);
static_assert(D2RL::Input::ActionRegistrationContextFieldEnd == 88);
static_assert(offsetof(D2RL::Input::ActionRegistration, displayNameKey) == 88);
static_assert(offsetof(D2RL::Input::ActionRegistration, categoryKey) == 96);
static_assert(D2RL::Input::ActionRegistrationDisplayNameKeyFieldEnd == 96);
static_assert(D2RL::Input::ActionRegistrationCategoryKeyFieldEnd == 104);
static_assert(D2RL::Input::ActionRegistrationSize == 104);
static_assert(offsetof(D2RL::InputService, getInputState) == 48);
static_assert(offsetof(D2RL::InputService, registerInputListener) == 88);
static_assert(offsetof(D2RL::InputService, startWorldAction) == 112);
static_assert(offsetof(D2RL::InputService, getGameWindowInfo) == 160);
static_assert(D2RL::InputServiceGetInputStateFieldEnd == 56);
static_assert(D2RL::InputServiceUnregisterListenerFieldEnd == 184);
static_assert(sizeof(D2RL::Input::InputEvent) == 80);
static_assert(sizeof(D2RL::Input::InputListenerRegistration) == 48);
static_assert(sizeof(D2RL::Input::InputState) == 72);
static_assert(sizeof(D2RL::Input::ControllerState) == 64);
static_assert(sizeof(D2RL::Input::ControllerInfo) == 32);
static_assert(sizeof(D2RL::Input::WorldActionEvent) == 112);
static_assert(sizeof(D2RL::Input::TextEvent) == 48);
static_assert(sizeof(D2RL::Input::GameWindowInfo) == 48);
static_assert(offsetof(D2RL::Input::GameWindowInfo, threadId) == 40);
static_assert(sizeof(D2RL::Input::WindowEvent) == 72);

static_assert(sizeof(D2RL::InventoryService) == 208);
static_assert(alignof(D2RL::InventoryService) == 8);
static_assert(static_cast<uint32_t>(D2RL::InventoryService::Id) == 5);
static_assert(D2RL::InventoryService::AbiVersion == 1);
static_assert(offsetof(D2RL::InventoryService, serviceSize) == 0);
static_assert(offsetof(D2RL::InventoryService, serviceVersion) == 4);
static_assert(offsetof(D2RL::InventoryService, registerPlayerPage) == 8);
static_assert(offsetof(D2RL::InventoryService, unregisterPlayerPage) == 16);
static_assert(offsetof(D2RL::InventoryService, getRegistrationInfo) == 24);
static_assert(offsetof(D2RL::InventoryService, configurePlayerPage) == 32);
static_assert(offsetof(D2RL::InventoryService, getPlayerPageConfigurationInfo) == 40);
static_assert(offsetof(D2RL::InventoryService, executeLocalPlayerMove) == 48);
static_assert(offsetof(D2RL::InventoryService, isItemTypeCodeKnown) == 56);
static_assert(offsetof(D2RL::InventoryService, configurePlayerPageItemPolicy) == 64);
static_assert(offsetof(D2RL::InventoryService, configurePlayerPageCharmPolicy) == 72);
static_assert(offsetof(D2RL::InventoryService, getLocalPlayer) == 80);
static_assert(offsetof(D2RL::InventoryService, getCursorItem) == 88);
static_assert(offsetof(D2RL::InventoryService, getEquippedItem) == 96);
static_assert(offsetof(D2RL::InventoryService, forEachInventoryItem) == 104);
static_assert(D2RL::InventoryServiceRequiredSize == 112);
static_assert(offsetof(D2RL::InventoryService, forEachGroundItem) == 112);
static_assert(D2RL::InventoryServiceGroundItemsFieldEnd == 120);
static_assert(offsetof(D2RL::InventoryService, resendInventory) == 120);
static_assert(D2RL::InventoryServiceResendInventoryFieldEnd == 128);
static_assert(offsetof(D2RL::InventoryService, forEachItemOfUnit) == 128);
static_assert(offsetof(D2RL::InventoryService, getItemAtPlace) == 136);
static_assert(offsetof(D2RL::InventoryService, getContainerInfo) == 144);
static_assert(offsetof(D2RL::InventoryService, findPlacement) == 152);
static_assert(offsetof(D2RL::InventoryService, getWeaponState) == 160);
static_assert(offsetof(D2RL::InventoryService, getGoldLimits) == 168);
static_assert(offsetof(D2RL::InventoryService, getAdvancedStashEntry) == 176);
static_assert(offsetof(D2RL::InventoryService, forEachAdvancedStashEntry) == 184);
static_assert(offsetof(D2RL::InventoryService, getAdvancedStashClass) == 192);
static_assert(D2RL::InventoryServiceUnitItemsFieldEnd == 136);
static_assert(D2RL::InventoryServicePlacesFieldEnd == 176);
static_assert(D2RL::InventoryServiceAdvancedStashFieldEnd == 200);
static_assert(D2RL::Inventory::MaxItemHandleRecordsPerPlugin == 16'384);
static_assert(offsetof(D2RL::InventoryService, requestItemMove) == 200);
static_assert(D2RL::InventoryServiceItemMoveFieldEnd == 208);
static_assert(D2RL::Inventory::MaxPendingItemMovesPerPlugin == 64);
static_assert(D2RL::Inventory::ItemMoveTimeoutMilliseconds == 5'000);
static_assert(D2RL::Inventory::ItemMoveRequestSize == 88);
static_assert(D2RL::Inventory::ItemMoveResultSize == 32);
static_assert(static_cast<uint32_t>(D2RL::Inventory::ItemMoveOutcome::Applied) == 0);
static_assert(static_cast<uint32_t>(D2RL::Inventory::ItemMoveOutcome::Refused) == 1);
static_assert(static_cast<uint32_t>(D2RL::Inventory::ItemMoveOutcome::TimedOut) == 2);
static_assert(static_cast<uint32_t>(D2RL::Inventory::ItemMoveOutcome::Cancelled) == 3);

static_assert(sizeof(D2RL::ItemService) == 200);
static_assert(alignof(D2RL::ItemService) == 8);
static_assert(static_cast<uint32_t>(D2RL::ItemService::Id) == 15);
static_assert(D2RL::ItemService::AbiVersion == 1);
static_assert(offsetof(D2RL::ItemService, serviceSize) == 0);
static_assert(offsetof(D2RL::ItemService, serviceVersion) == 4);
static_assert(offsetof(D2RL::ItemService, getItemInfo) == 8);
static_assert(offsetof(D2RL::ItemService, createItem) == 16);
static_assert(offsetof(D2RL::ItemService, editItem) == 24);
static_assert(offsetof(D2RL::ItemService, destroyItem) == 32);
static_assert(offsetof(D2RL::ItemService, executeTransaction) == 40);
static_assert(offsetof(D2RL::ItemService, editNativeItem) == 48);
static_assert(std::is_same_v<D2RL::Items::NativeItemEditCallback, void(__cdecl*)(const D2RL::PluginContext*, D2RL::Native::Unit*, void*) noexcept>);
static_assert(offsetof(D2RL::ItemService, executeExistingItemTransaction) == 56);
static_assert(offsetof(D2RL::ItemService, splitStack) == 64);
static_assert(offsetof(D2RL::ItemService, capabilities) == 72);
static_assert(offsetof(D2RL::ItemService, augmentItemAffix) == 80);
static_assert(offsetof(D2RL::ItemService, getItemDetails) == 88);
static_assert(offsetof(D2RL::ItemService, getItemTooltip) == 96);
static_assert(offsetof(D2RL::ItemService, getItemPreviewTooltip) == 104);
static_assert(D2RL::ItemServiceRequiredSize == 64);
static_assert(D2RL::ItemServiceSplitStackFieldEnd == 72);
static_assert(D2RL::ItemServiceCapabilitiesFieldEnd == 80);
static_assert(D2RL::ItemServiceAffixAugmentFieldEnd == 88);
static_assert(D2RL::ItemServiceDetailsFieldEnd == 96);
static_assert(D2RL::ItemServiceTooltipFieldEnd == 104);
static_assert(D2RL::ItemServicePreviewTooltipFieldEnd == 112);
static_assert(offsetof(D2RL::ItemService, pickUpGroundItem) == 112);
static_assert(D2RL::ItemServiceGroundPickupFieldEnd == 120);
static_assert(D2RL::Items::ItemServiceCapabilityBit(D2RL::Items::ItemServiceCapability::HostGoldPickup) == 4);
static_assert(D2RL::Items::GroundPickupHostGold == 1);
static_assert(offsetof(D2RL::Items::GroundPickupRequest, flags) == 4);
static_assert(offsetof(D2RL::Items::GroundPickupRequest, maxDistance) == 28);
static_assert(D2RL::Items::GroundPickupRequestRequiredSize == 32);
static_assert(D2RL::Items::GroundPickupRequestSize == 80);
static_assert(D2RL::Items::GroundPickupResultRequiredSize == 24);
static_assert(D2RL::Items::GroundPickupResultSize == 32);
static_assert(offsetof(D2RL::ItemService, getItemInfoForUnit) == 120);
static_assert(offsetof(D2RL::ItemService, isItemOfType) == 128);
static_assert(offsetof(D2RL::ItemService, isItemClassOfType) == 136);
static_assert(offsetof(D2RL::ItemService, getItemName) == 144);
static_assert(offsetof(D2RL::ItemService, getItemTooltipForUnit) == 152);
static_assert(offsetof(D2RL::ItemService, forEachSocketedItem) == 160);
static_assert(offsetof(D2RL::ItemService, getItemRequirements) == 168);
static_assert(offsetof(D2RL::ItemService, getAllowedBodyLocations) == 176);
static_assert(D2RL::ItemServiceUnitReadsFieldEnd == 168);
static_assert(D2RL::ItemServiceRequirementsFieldEnd == 184);

namespace ItemContract {

using namespace D2RL::Items;
using D2RL::Inventory::AdvancedStashEntry;
using D2RL::Inventory::ContainerInfo;
using D2RL::Inventory::GoldLimits;
using D2RL::Inventory::WeaponState;
using D2RL::SharedEvents::GroundItemLabelEvent;
using D2RL::SharedEvents::ItemTooltipEditEvent;

static_assert(static_cast<uint32_t>(ItemContainer::Socket) == 11);
static_assert(static_cast<uint32_t>(ItemContainer::AdvancedStash) == 12);
static_assert(static_cast<uint32_t>(ItemContainer::Vendor) == 13);
static_assert(static_cast<uint32_t>(Result::WrongThread) == 14);
static_assert(static_cast<uint32_t>(Result::NoSpace) == 15);
static_assert(static_cast<uint32_t>(Result::LimitReached) == 16);
static_assert(static_cast<uint32_t>(Result::InsufficientQuantity) == 17);
static_assert(static_cast<uint32_t>(D2RL::Inventory::Result::NotAuthoritative) == 12);
static_assert(static_cast<uint32_t>(D2RL::Inventory::Result::BufferTooSmall) == 13);
static_assert(static_cast<uint32_t>(D2RL::Inventory::Result::WrongThread) == 14);
static_assert(static_cast<uint32_t>(D2RL::Inventory::Result::NoSpace) == 15);
static_assert(static_cast<uint32_t>(D2RL::Inventory::Result::LimitReached) == 16);
static_assert(static_cast<uint32_t>(D2RL::Inventory::Result::InsufficientQuantity) == 17);

static_assert(sizeof(ItemPlace) == 48);
static_assert(offsetof(ItemPlace, structSize) == 0);
static_assert(offsetof(ItemPlace, flags) == 4);
static_assert(offsetof(ItemPlace, owner) == 8);
static_assert(offsetof(ItemPlace, container) == 16);
static_assert(offsetof(ItemPlace, placement) == 20);
static_assert(offsetof(ItemPlace, customPageHandle) == 24);
static_assert(offsetof(ItemPlace, x) == 32);
static_assert(offsetof(ItemPlace, y) == 36);
static_assert(offsetof(ItemPlace, page) == 40);
static_assert(offsetof(ItemPlace, reserved) == 44);
static_assert(ItemPlaceRequiredSize == 48);
static_assert(sizeof(ItemInfo) == 176);
static_assert(ItemInfoRequiredSize == 120);
static_assert(ItemInfoUnitFieldEnd == 176);
static_assert(offsetof(ItemInfo, unit) == 120);
static_assert(offsetof(ItemInfo, owner) == 128);
static_assert(offsetof(ItemInfo, socketParent) == 136);
static_assert(offsetof(ItemInfo, typeId) == 144);
static_assert(offsetof(ItemInfo, width) == 148);
static_assert(offsetof(ItemInfo, height) == 152);
static_assert(offsetof(ItemInfo, graphic) == 156);
static_assert(offsetof(ItemInfo, format) == 160);
static_assert(offsetof(ItemInfo, nativeFlags) == 164);
static_assert(offsetof(ItemInfo, traits) == 168);
static_assert(offsetof(ItemInfo, maximumQuantity) == 172);
static_assert(ItemTraitUsesDurability == 1 && ItemTraitStackable == 2);
static_assert(sizeof(ItemRequirements) == 32);
static_assert(offsetof(ItemRequirements, structSize) == 0);
static_assert(offsetof(ItemRequirements, flags) == 4);
static_assert(offsetof(ItemRequirements, level) == 8);
static_assert(offsetof(ItemRequirements, strength) == 12);
static_assert(offsetof(ItemRequirements, dexterity) == 16);
static_assert(offsetof(ItemRequirements, classId) == 20);
static_assert(offsetof(ItemRequirements, failedMask) == 24);
static_assert(offsetof(ItemRequirements, usable) == 28);
static_assert(RequirementLevel == 1 && RequirementStrength == 2 && RequirementDexterity == 4 && RequirementClass == 8);

static_assert(sizeof(ContainerInfo) == 24);
static_assert(offsetof(ContainerInfo, structSize) == 0);
static_assert(offsetof(ContainerInfo, flags) == 4);
static_assert(offsetof(ContainerInfo, width) == 8);
static_assert(offsetof(ContainerInfo, height) == 12);
static_assert(offsetof(ContainerInfo, freeCells) == 16);
static_assert(offsetof(ContainerInfo, slotCount) == 20);
static_assert(sizeof(WeaponState) == 48);
static_assert(offsetof(WeaponState, structSize) == 0);
static_assert(offsetof(WeaponState, flags) == 4);
static_assert(offsetof(WeaponState, activeSet) == 8);
static_assert(offsetof(WeaponState, stateFlags) == 12);
static_assert(offsetof(WeaponState, primaryRight) == 16);
static_assert(offsetof(WeaponState, primaryLeft) == 24);
static_assert(offsetof(WeaponState, secondaryRight) == 32);
static_assert(offsetof(WeaponState, secondaryLeft) == 40);
static_assert(D2RL::Inventory::WeaponStateTwoHanded == 1 && D2RL::Inventory::WeaponStateTwoWeapons == 2);
static_assert(sizeof(GoldLimits) == 24);
static_assert(offsetof(GoldLimits, structSize) == 0);
static_assert(offsetof(GoldLimits, flags) == 4);
static_assert(offsetof(GoldLimits, carried) == 8);
static_assert(offsetof(GoldLimits, personalStash) == 12);
static_assert(offsetof(GoldLimits, sharedStashTab) == 16);
static_assert(offsetof(GoldLimits, reserved) == 20);
static_assert(sizeof(AdvancedStashEntry) == 24);
static_assert(offsetof(AdvancedStashEntry, structSize) == 0);
static_assert(offsetof(AdvancedStashEntry, flags) == 4);
static_assert(offsetof(AdvancedStashEntry, classId) == 8);
static_assert(offsetof(AdvancedStashEntry, count) == 12);
static_assert(offsetof(AdvancedStashEntry, capacity) == 16);
static_assert(offsetof(AdvancedStashEntry, reserved) == 20);
static_assert(D2RL::Inventory::AdvancedStashTabAvailable == 1 && D2RL::Inventory::AdvancedStashRemoveOnly == 2 && D2RL::Inventory::AdvancedStashPreviousSeason == 4);

static_assert(sizeof(GroundItemLabelEvent) == 96);
static_assert(offsetof(GroundItemLabelEvent, hidden) == 72);
static_assert(offsetof(GroundItemLabelEvent, suffixLength) == 76);
static_assert(offsetof(GroundItemLabelEvent, suffix) == 80);
static_assert(offsetof(GroundItemLabelEvent, suffixCapacity) == 88);
static_assert(offsetof(GroundItemLabelEvent, reserved) == 92);
static_assert(sizeof(ItemTooltipEditEvent) == 80);
static_assert(offsetof(ItemTooltipEditEvent, remove) == 72);
static_assert(offsetof(ItemTooltipEditEvent, reserved) == 76);
using D2RL::SharedEvents::ItemTooltipEditPart;
using D2RL::SharedEvents::ItemTooltipPreviewEditEvent;
static_assert(D2RL::SharedEvents::ItemTooltipEditIncludePreviews == 1);
static_assert(D2RL::SharedEvents::ItemTooltipEditIncludeNamedParts == 2);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::ChanceToBlock) == 4);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::Durability) == 5);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::Quantity) == 6);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::RequiredStrength) == 7);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::RequiredDexterity) == 8);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::RequiredLevel) == 9);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::AttackSpeed) == 10);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::Sockets) == 11);
static_assert(static_cast<uint32_t>(ItemTooltipEditPart::ActionFooter) == 12);
static_assert(offsetof(ItemTooltipPreviewEditEvent, edit) == 0);
static_assert(offsetof(ItemTooltipPreviewEditEvent, isPreview) == sizeof(ItemTooltipEditEvent));
static_assert(offsetof(ItemTooltipPreviewEditEvent, code) == 84);
static_assert(offsetof(ItemTooltipPreviewEditEvent, quality) == 88);
static_assert(offsetof(ItemTooltipPreviewEditEvent, qualityRecordId) == 92);
static_assert(D2RL::SharedEvents::ItemTooltipEditEventPreviewFieldEnd == 96);
static_assert(D2RL::SharedEvents::ItemTooltipPreviewEditEventSize == 96);

}

static_assert(sizeof(D2RL::ItemInteractionService) == 104);
static_assert(alignof(D2RL::ItemInteractionService) == 8);
static_assert(static_cast<uint32_t>(D2RL::ItemInteractionService::Id) == 17);
static_assert(D2RL::ItemInteractionService::AbiVersion == 1);
static_assert(offsetof(D2RL::ItemInteractionService, serviceSize) == 0);
static_assert(offsetof(D2RL::ItemInteractionService, serviceVersion) == 4);
static_assert(offsetof(D2RL::ItemInteractionService, registerListener) == 8);
static_assert(offsetof(D2RL::ItemInteractionService, unregisterListener) == 16);
static_assert(offsetof(D2RL::ItemInteractionService, supportedContainerMask) == 24);
static_assert(D2RL::ItemInteractionServiceRequiredSize == 24);
static_assert(D2RL::ItemInteractionServiceSupportedContainerMaskFieldEnd == 28);
static_assert(offsetof(D2RL::ItemInteractionService, registerAutoPickupListener) == 32);
static_assert(D2RL::ItemInteractionServiceAutoPickupFieldEnd == 40);
static_assert(offsetof(D2RL::ItemInteractionService, registerItemChangeListener) == 40);
static_assert(offsetof(D2RL::ItemInteractionService, registerItemUseListener) == 48);
static_assert(offsetof(D2RL::ItemInteractionService, registerItemRequirementListener) == 56);
static_assert(offsetof(D2RL::ItemInteractionService, registerItemGenerationListener) == 64);
static_assert(offsetof(D2RL::ItemInteractionService, registerDurabilityLossListener) == 72);
static_assert(offsetof(D2RL::ItemInteractionService, registerCubeListener) == 80);
static_assert(offsetof(D2RL::ItemInteractionService, registerCubeOutputListener) == 88);
static_assert(offsetof(D2RL::ItemInteractionService, registerVendorPriceListener) == 96);
static_assert(D2RL::ItemInteractions::AutoPickupEventSize == 48);
static_assert(D2RL::ItemInteractions::AutoPickupListenerSize == 32);
static_assert(static_cast<uint32_t>(D2RL::ItemInteractions::ItemDecision::Native) == 0);
static_assert(static_cast<uint32_t>(D2RL::ItemInteractions::ItemDecision::Deny) == 1);
static_assert(static_cast<uint32_t>(D2RL::ItemInteractions::ItemDecision::Allow) == 2);
static_assert(static_cast<uint32_t>(D2RL::ItemInteractions::AutoPickupPhase::Admit) == 0);
static_assert(static_cast<uint32_t>(D2RL::ItemInteractions::AutoPickupPhase::Take) == 1);

static_assert(sizeof(D2RL::MutationService) == 104);
static_assert(alignof(D2RL::MutationService) == 8);
static_assert(static_cast<uint32_t>(D2RL::MutationService::Id) == 19);
static_assert(D2RL::MutationService::AbiVersion == 1);
static_assert(offsetof(D2RL::MutationService, serviceSize) == 0);
static_assert(offsetof(D2RL::MutationService, serviceVersion) == 4);
static_assert(offsetof(D2RL::MutationService, beginTransaction) == 8);
static_assert(offsetof(D2RL::MutationService, stageBytePatch) == 16);
static_assert(offsetof(D2RL::MutationService, stageRel32Patch) == 24);
static_assert(offsetof(D2RL::MutationService, stageInlineHook) == 32);
static_assert(offsetof(D2RL::MutationService, commit) == 40);
static_assert(offsetof(D2RL::MutationService, getInlineHookOriginal) == 48);
static_assert(offsetof(D2RL::MutationService, cancelTransaction) == 56);
static_assert(offsetof(D2RL::MutationService, stageRelay) == 64);
static_assert(D2RL::MutationServiceRequiredSize == 64);
static_assert(D2RL::MutationServiceStageRelayFieldEnd == 72);
static_assert(offsetof(D2RL::MutationService, stageFunctionWrap) == 72);
static_assert(D2RL::MutationServiceStageFunctionWrapFieldEnd == 80);
static_assert(offsetof(D2RL::MutationService, getFunctionWrapNext) == 80);
static_assert(D2RL::MutationServiceGetFunctionWrapNextFieldEnd == 88);
static_assert(offsetof(D2RL::MutationService, stageSiteHook) == 88);
static_assert(D2RL::MutationServiceStageSiteHookFieldEnd == 96);
static_assert(offsetof(D2RL::MutationService, revertTransaction) == 96);
static_assert(D2RL::MutationServiceRevertTransactionFieldEnd == 104);
static_assert(sizeof(D2RL::Mutations::RelayRequest) == 16);
static_assert(offsetof(D2RL::Mutations::RelayRequest, structSize) == 0);
static_assert(offsetof(D2RL::Mutations::RelayRequest, flags) == 4);
static_assert(offsetof(D2RL::Mutations::RelayRequest, target) == 8);
static_assert(D2RL::Mutations::RelayRequestRequiredSize == 16);
static_assert(static_cast<uint32_t>(D2RL::Mutations::Result::LimitReached) == 12);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::RollbackFailed) == 10);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::ReplacedByLoader) == 11);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::ChangedByLoader) == 12);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::ChangedByPlugin) == 13);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::RevisionMismatch) == 14);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::NotWrappable) == 15);
static_assert(static_cast<uint32_t>(D2RL::Mutations::FailureReason::UnsupportedInstruction) == 16);
static_assert(D2RL::Mutations::MaxFunctionWraps == 256);
static_assert(D2RL::Mutations::MaxSiteHooks == 256);
static_assert(D2RL::Mutations::MaxFunctionWrapLayers == 64);
static_assert(D2RL::Mutations::MinSiteHookSize == 5);
static_assert(D2RL::Mutations::MaxSiteHookSize == 32);
static_assert(sizeof(D2RL::Mutations::FunctionWrapRequest) == 40);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, structSize) == 0);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, flags) == 4);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, priority) == 8);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, reserved) == 12);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, functionRva) == 16);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, expectedRevision) == 24);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, reserved2) == 28);
static_assert(offsetof(D2RL::Mutations::FunctionWrapRequest, wrapper) == 32);
static_assert(D2RL::Mutations::FunctionWrapRequestRequiredSize == 40);
static_assert(sizeof(D2RL::Mutations::SiteHookRequest) == 56);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, structSize) == 0);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, flags) == 4);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, priority) == 8);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, reserved) == 12);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, rva) == 16);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, expectedBytes) == 24);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, expectedSize) == 32);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, reserved2) == 36);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, callback) == 40);
static_assert(offsetof(D2RL::Mutations::SiteHookRequest, userData) == 48);
static_assert(D2RL::Mutations::SiteHookRequestRequiredSize == 56);
static_assert(sizeof(D2RL::Mutations::SiteVector) == 16);
static_assert(offsetof(D2RL::Mutations::SiteVector, low) == 0);
static_assert(offsetof(D2RL::Mutations::SiteVector, high) == 8);
static_assert(sizeof(D2RL::Mutations::SiteContext) == 416);
static_assert(alignof(D2RL::Mutations::SiteContext) == 8);
static_assert(offsetof(D2RL::Mutations::SiteContext, structSize) == 0);
static_assert(offsetof(D2RL::Mutations::SiteContext, flags) == 4);
static_assert(offsetof(D2RL::Mutations::SiteContext, rva) == 8);
static_assert(offsetof(D2RL::Mutations::SiteContext, resumeRva) == 16);
static_assert(offsetof(D2RL::Mutations::SiteContext, rflags) == 24);
static_assert(offsetof(D2RL::Mutations::SiteContext, rax) == 32);
static_assert(offsetof(D2RL::Mutations::SiteContext, rcx) == 40);
static_assert(offsetof(D2RL::Mutations::SiteContext, rdx) == 48);
static_assert(offsetof(D2RL::Mutations::SiteContext, rbx) == 56);
static_assert(offsetof(D2RL::Mutations::SiteContext, rsp) == 64);
static_assert(offsetof(D2RL::Mutations::SiteContext, rbp) == 72);
static_assert(offsetof(D2RL::Mutations::SiteContext, rsi) == 80);
static_assert(offsetof(D2RL::Mutations::SiteContext, rdi) == 88);
static_assert(offsetof(D2RL::Mutations::SiteContext, r8) == 96);
static_assert(offsetof(D2RL::Mutations::SiteContext, r9) == 104);
static_assert(offsetof(D2RL::Mutations::SiteContext, r10) == 112);
static_assert(offsetof(D2RL::Mutations::SiteContext, r11) == 120);
static_assert(offsetof(D2RL::Mutations::SiteContext, r12) == 128);
static_assert(offsetof(D2RL::Mutations::SiteContext, r13) == 136);
static_assert(offsetof(D2RL::Mutations::SiteContext, r14) == 144);
static_assert(offsetof(D2RL::Mutations::SiteContext, r15) == 152);
static_assert(offsetof(D2RL::Mutations::SiteContext, xmm) == 160);
static_assert(sizeof(D2RL::Mutations::CommitResult) == 104);
static_assert(D2RL::Mutations::CommitResultRequiredSize == 24);
static_assert(offsetof(D2RL::Mutations::CommitResult, structSize) == 0);
static_assert(offsetof(D2RL::Mutations::CommitResult, flags) == 4);
static_assert(offsetof(D2RL::Mutations::CommitResult, result) == 8);
static_assert(offsetof(D2RL::Mutations::CommitResult, failureReason) == 12);
static_assert(offsetof(D2RL::Mutations::CommitResult, operation) == 16);
static_assert(offsetof(D2RL::Mutations::CommitResult, functionStartRva) == 24);
static_assert(offsetof(D2RL::Mutations::CommitResult, functionKind) == 32);
static_assert(offsetof(D2RL::Mutations::CommitResult, reserved) == 36);
static_assert(offsetof(D2RL::Mutations::CommitResult, ownerPluginId) == 40);

static_assert(sizeof(D2RL::OverlayService) == 272);
static_assert(alignof(D2RL::OverlayService) == 8);
static_assert(static_cast<uint32_t>(D2RL::OverlayService::Id) == 20);
static_assert(D2RL::OverlayService::AbiVersion == 1);
static_assert(offsetof(D2RL::OverlayService, serviceSize) == 0);
static_assert(offsetof(D2RL::OverlayService, serviceVersion) == 4);
static_assert(offsetof(D2RL::OverlayService, registerFrameCallback) == 8);
static_assert(offsetof(D2RL::OverlayService, unregisterFrameCallback) == 16);
static_assert(offsetof(D2RL::OverlayService, getMetrics) == 24);
static_assert(offsetof(D2RL::OverlayService, drawLine) == 32);
static_assert(offsetof(D2RL::OverlayService, drawRectangle) == 40);
static_assert(offsetof(D2RL::OverlayService, drawFilledRectangle) == 48);
static_assert(offsetof(D2RL::OverlayService, drawText) == 56);
static_assert(offsetof(D2RL::OverlayService, measureText) == 64);
static_assert(offsetof(D2RL::OverlayService, pushClip) == 72);
static_assert(offsetof(D2RL::OverlayService, popClip) == 80);
static_assert(D2RL::OverlayServiceRequiredSize == 88);
static_assert(offsetof(D2RL::OverlayService, registerFrameListener) == 88);
static_assert(offsetof(D2RL::OverlayService, unregisterListener) == 96);
static_assert(D2RL::OverlayServiceRegisterFrameListenerFieldEnd == 96);
static_assert(D2RL::OverlayServiceUnregisterListenerFieldEnd == 104);
static_assert(D2RL::OverlayServiceCreateImageFieldEnd == 112);
static_assert(D2RL::OverlayServiceLoadImageFieldEnd == 120);
static_assert(D2RL::OverlayServiceUpdateImageFieldEnd == 128);
static_assert(D2RL::OverlayServiceReleaseImageFieldEnd == 136);
static_assert(D2RL::OverlayServiceDrawImageFieldEnd == 144);
static_assert(D2RL::OverlayServiceDrawTrianglesFieldEnd == 152);
static_assert(D2RL::OverlayServiceDrawPolylineFieldEnd == 160);
static_assert(D2RL::OverlayServiceDrawCircleFieldEnd == 168);
static_assert(D2RL::OverlayServiceDrawFilledCircleFieldEnd == 176);
static_assert(D2RL::OverlayServiceCreateFontFieldEnd == 184);
static_assert(D2RL::OverlayServiceReleaseFontFieldEnd == 192);
static_assert(D2RL::OverlayServiceDrawStyledTextFieldEnd == 200);
static_assert(D2RL::OverlayServiceMeasureStyledTextFieldEnd == 208);
static_assert(D2RL::OverlayServiceGetProfileTextStyleFieldEnd == 216);
static_assert(D2RL::OverlayServiceGetViewInfoFieldEnd == 224);
static_assert(static_cast<uint32_t>(D2RL::Overlay::Phase::AfterGameUi) == 0);
static_assert(static_cast<uint32_t>(D2RL::Overlay::Phase::BeforeGameUi) == 1);
static_assert(static_cast<uint32_t>(D2RL::Overlay::ViewFlags::EarlyPhasesAvailable) == 1);
static_assert(static_cast<uint32_t>(D2RL::Overlay::ViewChange::Flags) == 32);
static_assert(D2RL::OverlayServiceRegisterViewChangedListenerFieldEnd == 232);
static_assert(D2RL::OverlayServiceUnitToScreenFieldEnd == 240);
static_assert(D2RL::OverlayServiceWorldToScreenFieldEnd == 248);
static_assert(D2RL::OverlayServiceScreenToWorldFieldEnd == 256);
static_assert(D2RL::OverlayServiceGetAutomapInfoFieldEnd == 264);
static_assert(D2RL::OverlayServiceWorldToAutomapFieldEnd == 272);
static_assert(std::is_same_v<decltype(D2RL::OverlayService::registerFrameListener),
	D2RL::Overlay::Result(__cdecl*)(const D2RL::PluginContext*, const D2RL::Overlay::FrameListenerRegistration*, D2RL::Overlay::ListenerHandle*) noexcept>);
static_assert(std::is_same_v<decltype(D2RL::OverlayService::unregisterListener), D2RL::Overlay::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::Overlay::ListenerHandle) noexcept>);
static_assert(static_cast<uint32_t>(D2RL::Overlay::Result::LimitReached) == 10);
static_assert(static_cast<uint32_t>(D2RL::Overlay::Result::NotAuthoritative) == 13);
static_assert(static_cast<uint32_t>(D2RL::Overlay::FrameResult::Drawn) == 0);
static_assert(static_cast<uint32_t>(D2RL::Overlay::FrameResult::KeepPrevious) == 1);
static_assert(static_cast<uint32_t>(D2RL::Overlay::FrameResult::Nothing) == 2);

static_assert(sizeof(D2RL::PluginCommunicationService) == 72);
static_assert(alignof(D2RL::PluginCommunicationService) == 8);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunicationService::Id) == 21);
static_assert(D2RL::PluginCommunicationService::AbiVersion == 1);
static_assert(offsetof(D2RL::PluginCommunicationService, serviceSize) == 0);
static_assert(offsetof(D2RL::PluginCommunicationService, serviceVersion) == 4);
static_assert(offsetof(D2RL::PluginCommunicationService, publishService) == 8);
static_assert(offsetof(D2RL::PluginCommunicationService, acquireService) == 16);
static_assert(offsetof(D2RL::PluginCommunicationService, releaseService) == 24);
static_assert(offsetof(D2RL::PluginCommunicationService, subscribeEvent) == 32);
static_assert(offsetof(D2RL::PluginCommunicationService, unsubscribeEvent) == 40);
static_assert(offsetof(D2RL::PluginCommunicationService, publishEvent) == 48);
static_assert(D2RL::PluginCommunicationServiceRequiredSize == 56);
static_assert(offsetof(D2RL::PluginCommunicationService, forEachPlugin) == 56);
static_assert(D2RL::PluginCommunicationServiceForEachPluginFieldEnd == 64);
static_assert(offsetof(D2RL::PluginCommunicationService, forEachPluginLoadResult) == 64);
static_assert(D2RL::PluginCommunicationServiceForEachPluginLoadResultFieldEnd == 72);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::Result::NotReady) == 13);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginLoadStatus::Loaded) == 1);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginLoadStatus::Disabled) == 2);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginLoadStatus::Rejected) == 3);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginLoadStatus::Failed) == 4);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginLoadStatus::Errored) == 5);
static_assert(D2RL::PluginCommunication::PluginLoadResultSize == 468);
static_assert(alignof(D2RL::PluginCommunication::PluginLoadResult) == 4);
static_assert(std::is_same_v<D2RL::PluginCommunication::PluginLoadResultCallback, bool(__cdecl*)(const D2RL::PluginCommunication::PluginLoadResult*, void*) noexcept>);
static_assert(std::is_same_v<decltype(D2RL::PluginCommunicationService::forEachPluginLoadResult),
	D2RL::PluginCommunication::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::PluginCommunication::PluginLoadResultCallback, void*, uint32_t*) noexcept>);
static_assert(sizeof(D2RL::PluginCommunication::PublishServiceRequest) == 32);
static_assert(sizeof(D2RL::PluginCommunication::AcquireServiceRequest) == 32);
static_assert(sizeof(D2RL::PluginCommunication::AcquiredService) == 32);
static_assert(sizeof(D2RL::PluginCommunication::PublishEventRequest) == 32);
static_assert(sizeof(D2RL::PluginCommunication::EventView) == 40);
static_assert(sizeof(D2RL::PluginCommunication::EventSubscription) == 48);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginState::Loading) == 1);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginState::Active) == 2);
static_assert(static_cast<uint32_t>(D2RL::PluginCommunication::PluginState::Failed) == 3);
static_assert(sizeof(D2RL::PluginCommunication::PluginListEntry) == 32);
static_assert(offsetof(D2RL::PluginCommunication::PluginListEntry, structSize) == 0);
static_assert(offsetof(D2RL::PluginCommunication::PluginListEntry, state) == 4);
static_assert(offsetof(D2RL::PluginCommunication::PluginListEntry, id) == 8);
static_assert(offsetof(D2RL::PluginCommunication::PluginListEntry, name) == 16);
static_assert(offsetof(D2RL::PluginCommunication::PluginListEntry, version) == 24);
static_assert(sizeof(D2RL::Overlay::Frame) == 40);
static_assert(sizeof(D2RL::Overlay::CallbackRegistration) == 32);
static_assert(sizeof(D2RL::Overlay::ListenerHandle) == 8);
static_assert(D2RL::Overlay::InvalidListenerHandle == 0);
static_assert(sizeof(D2RL::Overlay::FrameListenerRegistration) == 40);
static_assert(D2RL::Overlay::FrameListenerRegistrationRequiredSize == 40);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, flags) == 4);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, priority) == 8);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, reserved) == 12);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, phase) == 16);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, minIntervalMs) == 20);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, callback) == 24);
static_assert(offsetof(D2RL::Overlay::FrameListenerRegistration, userData) == 32);
static_assert(std::is_same_v<D2RL::Overlay::FrameListenerCallback, D2RL::Overlay::FrameResult(__cdecl*)(const D2RL::PluginContext*, const D2RL::Overlay::Frame*, void*) noexcept>);
static_assert(sizeof(D2RL::Overlay::Metrics) == 32);
static_assert(sizeof(D2RL::Overlay::LineRequest) == 56);
static_assert(sizeof(D2RL::Overlay::RectangleRequest) == 56);
static_assert(sizeof(D2RL::Overlay::FilledRectangleRequest) == 56);
static_assert(sizeof(D2RL::Overlay::TextRequest) == 64);
static_assert(sizeof(D2RL::Overlay::MeasureTextRequest) == 40);
static_assert(sizeof(D2RL::Overlay::TextMetrics) == 16);
static_assert(sizeof(D2RL::Overlay::ClipRequest) == 32);

static_assert(sizeof(D2RL::LifecycleService) == 144);
static_assert(D2RL::LifecycleServiceRegisterPlayerResurrectedListenerFieldEnd == 136);
static_assert(offsetof(D2RL::LifecycleService, registerPlayerResurrectedListener) == 128);
static_assert(offsetof(D2RL::LifecycleService, registerPluginLoadCompleteListener) == 136);
static_assert(D2RL::LifecycleServiceRegisterPluginLoadCompleteListenerFieldEnd == 144);
static_assert(static_cast<uint32_t>(D2RL::Lifecycle::HostEventKind::PluginLoadComplete) == 8);
static_assert(D2RL::Lifecycle::PluginLoadCompleteEventSize == 16 && alignof(D2RL::Lifecycle::PluginLoadCompleteEvent) == 4);
static_assert(D2RL::Lifecycle::PluginLoadCompleteListenerSize == 32 && alignof(D2RL::Lifecycle::PluginLoadCompleteListener) == 8);
static_assert(std::is_same_v<D2RL::Lifecycle::PluginLoadCompleteCallback, void(__cdecl*)(const D2RL::PluginContext*, const D2RL::Lifecycle::PluginLoadCompleteEvent*, void*) noexcept>);
static_assert(std::is_same_v<decltype(D2RL::LifecycleService::registerPluginLoadCompleteListener),
	D2RL::Lifecycle::Result(__cdecl*)(const D2RL::PluginContext*, const D2RL::Lifecycle::PluginLoadCompleteListener*, D2RL::Lifecycle::ListenerHandle*) noexcept>);
static_assert(alignof(D2RL::LifecycleService) == 8);
static_assert(static_cast<uint32_t>(D2RL::LifecycleService::Id) == 1);
static_assert(D2RL::LifecycleService::AbiVersion == 1);
static_assert(offsetof(D2RL::LifecycleService, serviceSize) == 0);
static_assert(offsetof(D2RL::LifecycleService, serviceVersion) == 4);
static_assert(offsetof(D2RL::LifecycleService, registerDataTablesLoadedListener) == 8);
static_assert(offsetof(D2RL::LifecycleService, unregisterDataTablesLoadedListener) == 16);
static_assert(offsetof(D2RL::LifecycleService, registerGameplayEventListener) == 24);
static_assert(offsetof(D2RL::LifecycleService, unregisterGameplayEventListener) == 32);
static_assert(offsetof(D2RL::LifecycleService, registerMonsterDeathListener) == 40);
static_assert(offsetof(D2RL::LifecycleService, unregisterMonsterDeathListener) == 48);
static_assert(offsetof(D2RL::LifecycleService, registerCharacterCreatedListener) == 56);
static_assert(offsetof(D2RL::LifecycleService, unregisterCharacterCreatedListener) == 64);
static_assert(D2RL::LifecycleServiceRequiredSize == 56);
static_assert(D2RL::LifecycleServiceCharacterCreatedFieldEnd == 72);
static_assert(offsetof(D2RL::LifecycleService, registerHostGameListener) == 72);
static_assert(offsetof(D2RL::LifecycleService, registerHostPlayerListener) == 80);
static_assert(offsetof(D2RL::LifecycleService, unregisterListener) == 88);
static_assert(offsetof(D2RL::LifecycleService, registerStartupListener) == 96);
static_assert(D2RL::LifecycleServiceRegisterStartupListenerFieldEnd == 104);
static_assert(D2RL::LifecycleServiceRegisterUnitAppearedListenerFieldEnd == 112);
static_assert(D2RL::LifecycleServiceRegisterUnitRemovedListenerFieldEnd == 120);
static_assert(D2RL::LifecycleServiceRegisterMonsterDropListenerFieldEnd == 128);
static_assert(D2RL::Lifecycle::UnitAppearedEventSize == 16);
static_assert(D2RL::Lifecycle::UnitRemovedEventSize == 16);
static_assert(D2RL::Lifecycle::MonsterDropEventSize == 48);
static_assert(D2RL::Lifecycle::UnitAppearedListenerSize == 32);
static_assert(D2RL::Lifecycle::UnitRemovedListenerSize == 32);
static_assert(D2RL::Lifecycle::MonsterDropListenerSize == 32);
static_assert(static_cast<uint32_t>(D2RL::Lifecycle::Result::CallbackFault) == 10);
static_assert(static_cast<uint32_t>(D2RL::Lifecycle::HostEventKind::HostGameStarted) == 1);
static_assert(static_cast<uint32_t>(D2RL::Lifecycle::HostEventKind::StartupComplete) == 6);
static_assert(sizeof(D2RL::Lifecycle::HostGameEvent) == 32);
static_assert(sizeof(D2RL::Lifecycle::HostPlayerEvent) == 40);
static_assert(sizeof(D2RL::Lifecycle::CharacterCreatedEvent) == 32);
static_assert(sizeof(D2RL::Lifecycle::CharacterCreatedListener) == 24);
static_assert(sizeof(D2RL::Lifecycle::UnitIdentity) == 16);
static_assert(sizeof(D2RL::Lifecycle::MonsterDeathEvent) == 56);
static_assert(sizeof(D2RL::Lifecycle::MonsterDeathListener) == 24);
static_assert(offsetof(D2RL::Lifecycle::MonsterDeathEvent, monster) == 24);
static_assert(offsetof(D2RL::Lifecycle::MonsterDeathEvent, killer) == 40);

static_assert(sizeof(D2RL::LocalizationService) == 56);
static_assert(alignof(D2RL::LocalizationService) == 8);
static_assert(static_cast<uint32_t>(D2RL::LocalizationService::Id) == 14);
static_assert(D2RL::LocalizationService::AbiVersion == 2);
static_assert(offsetof(D2RL::LocalizationService, serviceSize) == 0);
static_assert(offsetof(D2RL::LocalizationService, serviceVersion) == 4);
static_assert(offsetof(D2RL::LocalizationService, getStringById) == 8);
static_assert(offsetof(D2RL::LocalizationService, getStringByKey) == 16);
static_assert(D2RL::LocalizationServiceRequiredSize == 24);

static_assert(D2RL::LocalizationServiceSize == 56);
static_assert(offsetof(D2RL::LocalizationService, getStringId) == 24 && D2RL::LocalizationServiceGetStringIdFieldEnd == 32);
static_assert(offsetof(D2RL::LocalizationService, getLanguage) == 32 && D2RL::LocalizationServiceGetLanguageFieldEnd == 40);
static_assert(offsetof(D2RL::LocalizationService, registerLanguageListener) == 40 && D2RL::LocalizationServiceRegisterLanguageListenerFieldEnd == 48);
static_assert(offsetof(D2RL::LocalizationService, unregisterLanguageListener) == 48 && D2RL::LocalizationServiceUnregisterLanguageListenerFieldEnd == 56);
static_assert(static_cast<uint32_t>(D2RL::Localization::Result::WrongThread) == 7);
static_assert(static_cast<uint32_t>(D2RL::Localization::Result::LimitReached) == 8);
static_assert(sizeof(D2RL::Localization::LanguageInfo) == 24);
static_assert(offsetof(D2RL::Localization::LanguageInfo, languageIndex) == 8);
static_assert(offsetof(D2RL::Localization::LanguageInfo, code) == 12);
static_assert(offsetof(D2RL::Localization::LanguageInfo, reserved) == 20);
static_assert(sizeof(D2RL::Localization::LanguageChangedEvent) == 32);
static_assert(offsetof(D2RL::Localization::LanguageChangedEvent, previousIndex) == 8);
static_assert(offsetof(D2RL::Localization::LanguageChangedEvent, currentIndex) == 12);
static_assert(offsetof(D2RL::Localization::LanguageChangedEvent, previousCode) == 16);
static_assert(offsetof(D2RL::Localization::LanguageChangedEvent, currentCode) == 24);
static_assert(sizeof(D2RL::Localization::LanguageListener) == 32);
static_assert(offsetof(D2RL::Localization::LanguageListener, priority) == 8);
static_assert(offsetof(D2RL::Localization::LanguageListener, callback) == 16);
static_assert(offsetof(D2RL::Localization::LanguageListener, userData) == 24);

static_assert(sizeof(D2RL::NetworkService) == 176);
static_assert(alignof(D2RL::NetworkService) == 8);
static_assert(static_cast<uint32_t>(D2RL::NetworkService::Id) == 6);
static_assert(D2RL::NetworkService::AbiVersion == 1);
static_assert(offsetof(D2RL::NetworkService, serviceSize) == 0);
static_assert(offsetof(D2RL::NetworkService, serviceVersion) == 4);
static_assert(offsetof(D2RL::NetworkService, registerChannel) == 8);
static_assert(offsetof(D2RL::NetworkService, unregisterChannel) == 16);
static_assert(offsetof(D2RL::NetworkService, getChannelInfo) == 24);
static_assert(offsetof(D2RL::NetworkService, connectToHost) == 32);
static_assert(offsetof(D2RL::NetworkService, sendToHost) == 40);
static_assert(offsetof(D2RL::NetworkService, sendToClient) == 48);
static_assert(offsetof(D2RL::NetworkService, getPeerPlayer) == 56);
static_assert(offsetof(D2RL::NetworkService, observeClientCommands) == 64);
static_assert(offsetof(D2RL::NetworkService, unobserveClientCommands) == 72);
static_assert(offsetof(D2RL::NetworkService, wrapClientCommand) == 80);
static_assert(offsetof(D2RL::NetworkService, unwrapClientCommand) == 88);
static_assert(offsetof(D2RL::NetworkService, observeServerCommands) == 96);
static_assert(offsetof(D2RL::NetworkService, unobserveServerCommands) == 104);
static_assert(offsetof(D2RL::NetworkService, wrapServerCommand) == 112);
static_assert(offsetof(D2RL::NetworkService, unwrapServerCommand) == 120);
static_assert(offsetof(D2RL::NetworkService, wrapOutgoingClientCommand) == 128);
static_assert(offsetof(D2RL::NetworkService, unwrapOutgoingClientCommand) == 136);
static_assert(offsetof(D2RL::NetworkService, wrapClientCommandSet) == 144);
static_assert(offsetof(D2RL::NetworkService, wrapServerCommandSet) == 152);
static_assert(offsetof(D2RL::NetworkService, wrapOutgoingClientCommandSet) == 160);
static_assert(offsetof(D2RL::NetworkService, sendClientCommand) == 168);
// The V1 table of SDK 0.3.0 had 64 bytes. Its end must not move, so a plugin that
// checks it still loads.
static_assert(D2RL::NetworkServiceRequiredSize == 64);
static_assert(D2RL::NetworkServiceGetPeerPlayerFieldEnd == 64);
static_assert(D2RL::NetworkServiceObserveClientCommandsFieldEnd == 72);
static_assert(D2RL::NetworkServiceUnobserveClientCommandsFieldEnd == 80);
static_assert(D2RL::NetworkServiceWrapClientCommandFieldEnd == 88);
static_assert(D2RL::NetworkServiceUnwrapClientCommandFieldEnd == 96);
static_assert(D2RL::NetworkServiceObserveServerCommandsFieldEnd == 104);
static_assert(D2RL::NetworkServiceUnobserveServerCommandsFieldEnd == 112);
static_assert(D2RL::NetworkServiceWrapServerCommandFieldEnd == 120);
static_assert(D2RL::NetworkServiceUnwrapServerCommandFieldEnd == 128);
static_assert(D2RL::NetworkServiceWrapOutgoingClientCommandFieldEnd == 136);
static_assert(D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd == 144);
static_assert(D2RL::NetworkServiceWrapClientCommandSetFieldEnd == 152);
static_assert(D2RL::NetworkServiceWrapServerCommandSetFieldEnd == 160);
static_assert(D2RL::NetworkServiceWrapOutgoingClientCommandSetFieldEnd == 168);
static_assert(D2RL::NetworkServiceSendClientCommandFieldEnd == 176);
static_assert(D2RL::Network::MaxPayloadSize == 4'096);

// Client command observers: the types and the limits.
static_assert(static_cast<uint32_t>(D2RL::Network::Result::LimitReached) == 16);
static_assert(D2RL::Network::MaxClientCommandObserversPerPlugin == 8);
static_assert(D2RL::Network::MaxClientCommandObservers == 64);
static_assert(D2RL::Network::InvalidClientCommandObserverHandle == 0);
static_assert(D2RL::Network::InvalidClientCommandClientId == 0xFFFFFFFFU);
static_assert(sizeof(D2RL::Network::ClientCommandEvent) == 48);
static_assert(alignof(D2RL::Network::ClientCommandEvent) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, structSize) == 0);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, opcode) == 4);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, clientId) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, size) == 12);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, bytes) == 16);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, result) == 24);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, owner) == 32);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, flags) == 36);
static_assert(offsetof(D2RL::Network::ClientCommandEvent, player) == 40);
static_assert(D2RL::Network::ClientCommandEventSize == 48);
static_assert(D2RL::Network::ClientCommandEventRequiredSize == 40);
static_assert(sizeof(D2RL::Network::ClientCommandObserverRegistration) == 56);
static_assert(alignof(D2RL::Network::ClientCommandObserverRegistration) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandObserverRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::ClientCommandObserverRegistration, flags) == 4);
static_assert(offsetof(D2RL::Network::ClientCommandObserverRegistration, opcodes) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandObserverRegistration, callback) == 40);
static_assert(offsetof(D2RL::Network::ClientCommandObserverRegistration, userData) == 48);
static_assert(D2RL::Network::ClientCommandObserverRegistrationSize == 56);
static_assert(D2RL::Network::ClientCommandObserverRegistrationRequiredSize == 56);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandOwner::Native) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandOwner::D2RLoader) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandOwner::Plugin) == 3);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandFlags::None) == 0);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandFlags::Handled) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandFlags::Dropped) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandFlags::Ignored) == 4);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandFlags::Modified) == 8);

// Client command wrappers: the types, the limits, and the layouts.
static_assert(static_cast<uint32_t>(D2RL::Network::Result::AlreadyRegistered) == 17);
static_assert(static_cast<uint32_t>(D2RL::Network::Result::WrongThread) == 18);
static_assert(static_cast<uint32_t>(D2RL::Network::Result::Dropped) == 19);
static_assert(D2RL::Network::MaxCommandWrapperSetsPerPlugin == 8);
static_assert(D2RL::Network::MaxCommandWrapperLayersPerOpcode == 64);
static_assert(D2RL::Network::MaxClientCommandWrappersPerOpcode == 8);
static_assert(D2RL::Network::MaxClientCommandWrappers == 64);
static_assert(D2RL::Network::InvalidClientCommandWrapperHandle == 0);
static_assert(D2RL::Network::ClientCommandCallNextError == INT64_MIN);
static_assert(sizeof(D2RL::Network::ClientCommandWrapperHandle) == 8);
static_assert(sizeof(D2RL::Network::ClientCommandOutcome) == 4);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandOutcome::Done) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandOutcome::Rejected) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::ClientCommandOutcome::PassThrough) == 3);
static_assert(sizeof(D2RL::Network::ClientCommandRequest) == 56);
static_assert(alignof(D2RL::Network::ClientCommandRequest) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, structSize) == 0);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, opcode) == 4);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, clientId) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, size) == 12);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, player) == 16);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, bytes) == 24);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, callNext) == 32);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, callNextToken) == 40);
static_assert(offsetof(D2RL::Network::ClientCommandRequest, callNextWith) == 48);
static_assert(D2RL::Network::ClientCommandRequestSize == 56);
static_assert(D2RL::Network::ClientCommandRequestRequiredSize == 48);
static_assert(D2RL::Network::ClientCommandRequestCallNextWithFieldEnd == 56);
static_assert(sizeof(D2RL::Network::ClientCommandWrapperRegistration) == 24);
static_assert(alignof(D2RL::Network::ClientCommandWrapperRegistration) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperRegistration, userData) == 16);
static_assert(D2RL::Network::ClientCommandWrapperRegistrationSize == 24);
static_assert(D2RL::Network::ClientCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(D2RL::Network::ClientCommandWrapperSetRegistration) == 64);
static_assert(alignof(D2RL::Network::ClientCommandWrapperSetRegistration) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, flags) == 4);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, priority) == 8);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, reserved) == 12);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, opcodes) == 16);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, callback) == 48);
static_assert(offsetof(D2RL::Network::ClientCommandWrapperSetRegistration, userData) == 56);
static_assert(D2RL::Network::ClientCommandWrapperSetRegistrationSize == 64);

// Outgoing client command wrappers: the types, the limits, and the layouts.
static_assert(D2RL::Network::MaxOutgoingClientCommandWrappersPerOpcode == 8);
static_assert(D2RL::Network::MaxOutgoingClientCommandWrappers == 64);
static_assert(D2RL::Network::InvalidOutgoingClientCommandWrapperHandle == 0);
static_assert(D2RL::Network::OutgoingClientCommandCallNextError == INT64_MIN);
static_assert(sizeof(D2RL::Network::OutgoingClientCommandWrapperHandle) == 8);
static_assert(sizeof(D2RL::Network::OutgoingClientCommandOutcome) == 4);
static_assert(static_cast<uint32_t>(D2RL::Network::OutgoingClientCommandOutcome::Done) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::OutgoingClientCommandOutcome::Rejected) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::OutgoingClientCommandOutcome::PassThrough) == 3);
static_assert(sizeof(D2RL::Network::OutgoingClientCommandRequest) == 56);
static_assert(alignof(D2RL::Network::OutgoingClientCommandRequest) == 8);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, structSize) == 0);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, opcode) == 4);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, size) == 8);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, player) == 16);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, bytes) == 24);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, callNext) == 32);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, callNextToken) == 40);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandRequest, callNextWith) == 48);
static_assert(D2RL::Network::OutgoingClientCommandRequestSize == 56);
static_assert(D2RL::Network::OutgoingClientCommandRequestRequiredSize == 48);
static_assert(D2RL::Network::OutgoingClientCommandRequestCallNextWithFieldEnd == 56);
static_assert(sizeof(D2RL::Network::OutgoingClientCommandWrapperRegistration) == 24);
static_assert(alignof(D2RL::Network::OutgoingClientCommandWrapperRegistration) == 8);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperRegistration, userData) == 16);
static_assert(D2RL::Network::OutgoingClientCommandWrapperRegistrationSize == 24);
static_assert(D2RL::Network::OutgoingClientCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration) == 64);
static_assert(alignof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration) == 8);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, flags) == 4);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, priority) == 8);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, reserved) == 12);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, opcodes) == 16);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, callback) == 48);
static_assert(offsetof(D2RL::Network::OutgoingClientCommandWrapperSetRegistration, userData) == 56);
static_assert(D2RL::Network::OutgoingClientCommandWrapperSetRegistrationSize == 64);

// The layouts of client_commands.h: size, field offsets, and opcodes. These are
// contracts. A change here is a breaking change for plugins.
static_assert(alignof(D2RL::ClientCommands::OpcodeMask) == 8);
static_assert(sizeof(D2RL::ClientCommands::OpcodeMask) == 32);
static_assert(D2RL::ClientCommands::OpcodeCount == 256);
static_assert(D2RL::ClientCommands::StatChangeOpcode == 0x3A);
static_assert(D2RL::ClientCommands::DropGoldOpcode == 0x47);
static_assert(D2RL::ClientCommands::ClientShareOpcode == 0x61);
static_assert(D2RL::ClientCommands::DebugDataRequestOpcode == 0x62);
static_assert(D2RL::ClientCommands::SetChronicleCosmeticsOpcode == 0x65);
static_assert(alignof(D2RL::ClientCommands::StatChangeCommand) == 1);
static_assert(sizeof(D2RL::ClientCommands::StatChangeCommand) == 5);
static_assert(offsetof(D2RL::ClientCommands::StatChangeCommand, statId) == 1);
static_assert(offsetof(D2RL::ClientCommands::StatChangeCommand, countMinusOne) == 3);
static_assert(alignof(D2RL::ClientCommands::DropGoldCommand) == 1);
static_assert(sizeof(D2RL::ClientCommands::DropGoldCommand) == 9);
static_assert(offsetof(D2RL::ClientCommands::DropGoldCommand, claimedGold) == 1);
static_assert(offsetof(D2RL::ClientCommands::DropGoldCommand, amount) == 5);
static_assert(alignof(D2RL::ClientCommands::ClientShareCommandHeader) == 1);
static_assert(sizeof(D2RL::ClientCommands::ClientShareCommandHeader) == 3);
static_assert(offsetof(D2RL::ClientCommands::ClientShareCommandHeader, shareType) == 1);
static_assert(offsetof(D2RL::ClientCommands::ClientShareCommandHeader, payloadLength) == 2);
static_assert(alignof(D2RL::ClientCommands::DebugDataRequestCommand) == 1);
static_assert(sizeof(D2RL::ClientCommands::DebugDataRequestCommand) == 13);
static_assert(offsetof(D2RL::ClientCommands::DebugDataRequestCommand, category) == 1);
static_assert(offsetof(D2RL::ClientCommands::DebugDataRequestCommand, argument1) == 5);
static_assert(offsetof(D2RL::ClientCommands::DebugDataRequestCommand, argument2) == 9);
static_assert(D2RL::ClientCommands::AdvancedStashItemOpcode == 0x63);
static_assert(D2RL::ClientCommands::AdvancedStashMove == 0 && D2RL::ClientCommands::AdvancedStashTakeOne == 1);
static_assert(D2RL::ClientCommands::AdvancedStashTakeMany == 2 && D2RL::ClientCommands::AdvancedStashMoveAll == 3);
static_assert(D2RL::ClientCommands::AdvancedStashTakeToInventory == 1 && D2RL::ClientCommands::AdvancedStashTakeToCube == 2 && D2RL::ClientCommands::AdvancedStashTakeToBelt == 3);
static_assert(alignof(D2RL::ClientCommands::AdvancedStashItemCommand) == 1);
static_assert(sizeof(D2RL::ClientCommands::AdvancedStashItemCommand) == 25);
static_assert(D2RL::ClientCommands::AdvancedStashItemCommandSize == 25);
static_assert(offsetof(D2RL::ClientCommands::AdvancedStashItemCommand, subcommand) == 1);
static_assert(offsetof(D2RL::ClientCommands::AdvancedStashItemCommand, itemId) == 5);
static_assert(offsetof(D2RL::ClientCommands::AdvancedStashItemCommand, stashId) == 9);
static_assert(offsetof(D2RL::ClientCommands::AdvancedStashItemCommand, param0) == 13);
static_assert(offsetof(D2RL::ClientCommands::AdvancedStashItemCommand, param1) == 17);
static_assert(offsetof(D2RL::ClientCommands::AdvancedStashItemCommand, param2) == 21);
static_assert(alignof(D2RL::ClientCommands::SetChronicleCosmeticsCommand) == 1);
static_assert(sizeof(D2RL::ClientCommands::SetChronicleCosmeticsCommand) == 13);
static_assert(offsetof(D2RL::ClientCommands::SetChronicleCosmeticsCommand, stateId) == 1);
static_assert(offsetof(D2RL::ClientCommands::SetChronicleCosmeticsCommand, selectedValue) == 5);
static_assert(offsetof(D2RL::ClientCommands::SetChronicleCosmeticsCommand, auxiliaryFlag) == 9);

// The mask helpers. Opcode N is bit (N % 64) of words[N / 64].
static_assert(D2RL::ClientCommands::MakeOpcodeMask().words[0] == 0 && D2RL::ClientCommands::MakeOpcodeMask().words[3] == 0);
static_assert(D2RL::ClientCommands::MakeOpcodeMask(0x3A, 0x47).words[0] == (uint64_t { 1 } << 0x3A));
static_assert(D2RL::ClientCommands::MakeOpcodeMask(0x3A, 0x47).words[1] == (uint64_t { 1 } << 0x07));
static_assert(D2RL::ClientCommands::MakeOpcodeMask(0x65).words[1] == (uint64_t { 1 } << 0x25));
static_assert(D2RL::ClientCommands::MakeOpcodeMask(0xFF).words[3] == (uint64_t { 1 } << 63));
static_assert(D2RL::ClientCommands::HasOpcode(D2RL::ClientCommands::MakeOpcodeMask(0x3A, 0x47), 0x47));
static_assert(!D2RL::ClientCommands::HasOpcode(D2RL::ClientCommands::MakeOpcodeMask(0x3A, 0x47), 0x48));

// Server command observers: the types and the limits.
static_assert(D2RL::Network::MaxServerCommandObserversPerPlugin == 8);
static_assert(D2RL::Network::MaxServerCommandObservers == 64);
static_assert(D2RL::Network::InvalidServerCommandObserverHandle == 0);
static_assert(sizeof(D2RL::Network::ServerCommandObserverHandle) == 8);
static_assert(sizeof(D2RL::Network::ServerCommandEvent) == 32);
static_assert(alignof(D2RL::Network::ServerCommandEvent) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandEvent, structSize) == 0);
static_assert(offsetof(D2RL::Network::ServerCommandEvent, opcode) == 4);
static_assert(offsetof(D2RL::Network::ServerCommandEvent, size) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandEvent, bytes) == 16);
static_assert(offsetof(D2RL::Network::ServerCommandEvent, owner) == 24);
static_assert(offsetof(D2RL::Network::ServerCommandEvent, flags) == 28);
static_assert(D2RL::Network::ServerCommandEventSize == 32);
static_assert(D2RL::Network::ServerCommandEventRequiredSize == 32);
static_assert(sizeof(D2RL::Network::ServerCommandObserverRegistration) == 56);
static_assert(alignof(D2RL::Network::ServerCommandObserverRegistration) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandObserverRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::ServerCommandObserverRegistration, flags) == 4);
static_assert(offsetof(D2RL::Network::ServerCommandObserverRegistration, opcodes) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandObserverRegistration, callback) == 40);
static_assert(offsetof(D2RL::Network::ServerCommandObserverRegistration, userData) == 48);
static_assert(D2RL::Network::ServerCommandObserverRegistrationSize == 56);
static_assert(D2RL::Network::ServerCommandObserverRegistrationRequiredSize == 56);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandOwner::Native) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandOwner::D2RLoader) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandOwner::Plugin) == 3);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandFlags::None) == 0);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandFlags::Handled) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandFlags::Dropped) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandFlags::Ignored) == 4);

// Server command wrappers: the types and the limits. The limits are separate from the
// limits of the client command wrappers.
static_assert(D2RL::Network::MaxServerCommandWrappersPerOpcode == 8);
static_assert(D2RL::Network::MaxServerCommandWrappers == 64);
static_assert(D2RL::Network::InvalidServerCommandWrapperHandle == 0);
static_assert(D2RL::Network::ServerCommandCallNextError == INT64_MIN);
static_assert(D2RL::Network::ServerCommandCallNextError == D2RL::Network::ClientCommandCallNextError);
static_assert(sizeof(D2RL::Network::ServerCommandWrapperHandle) == 8);
static_assert(sizeof(D2RL::Network::ServerCommandOutcome) == 4);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandOutcome::Done) == 1);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandOutcome::Rejected) == 2);
static_assert(static_cast<uint32_t>(D2RL::Network::ServerCommandOutcome::PassThrough) == 3);
static_assert(sizeof(D2RL::Network::ServerCommandRequest) == 48);
static_assert(alignof(D2RL::Network::ServerCommandRequest) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, structSize) == 0);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, opcode) == 4);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, size) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, player) == 16);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, bytes) == 24);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, callNext) == 32);
static_assert(offsetof(D2RL::Network::ServerCommandRequest, callNextToken) == 40);
static_assert(D2RL::Network::ServerCommandRequestSize == 48);
static_assert(D2RL::Network::ServerCommandRequestRequiredSize == 48);
static_assert(sizeof(D2RL::Network::ServerCommandWrapperRegistration) == 24);
static_assert(alignof(D2RL::Network::ServerCommandWrapperRegistration) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperRegistration, userData) == 16);
static_assert(D2RL::Network::ServerCommandWrapperRegistrationSize == 24);
static_assert(D2RL::Network::ServerCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(D2RL::Network::ServerCommandWrapperSetRegistration) == 64);
static_assert(alignof(D2RL::Network::ServerCommandWrapperSetRegistration) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, structSize) == 0);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, flags) == 4);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, priority) == 8);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, reserved) == 12);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, opcodes) == 16);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, callback) == 48);
static_assert(offsetof(D2RL::Network::ServerCommandWrapperSetRegistration, userData) == 56);
static_assert(D2RL::Network::ServerCommandWrapperSetRegistrationSize == 64);

// The layouts of server_commands.h: size, field offsets, and opcodes. These are
// contracts. A change here is a breaking change for plugins.
static_assert(D2RL::ServerCommands::GameOpcodeCount == 0xAF);
static_assert(D2RL::ServerCommands::MaxCorrectPathPoints == 50);
static_assert(D2RL::ServerCommands::CorrectPathOpcode == 0x2B);
static_assert(D2RL::ServerCommands::PlaySoundOpcode == 0x2C);
static_assert(alignof(D2RL::ServerCommands::PathPoint) == 1);
static_assert(sizeof(D2RL::ServerCommands::PathPoint) == 4);
static_assert(offsetof(D2RL::ServerCommands::PathPoint, x) == 0);
static_assert(offsetof(D2RL::ServerCommands::PathPoint, y) == 2);
static_assert(D2RL::ServerCommands::WarpXYOpcode == 0x15);
static_assert(D2RL::ServerCommands::WarpXYRefreshLocalView == 0x01 && D2RL::ServerCommands::WarpXYMovePathTarget == 0x02);
static_assert(alignof(D2RL::ServerCommands::WarpXYCommand) == 1);
static_assert(sizeof(D2RL::ServerCommands::WarpXYCommand) == 11);
static_assert(D2RL::ServerCommands::WarpXYCommandSize == 11);
static_assert(offsetof(D2RL::ServerCommands::WarpXYCommand, unitType) == 1);
static_assert(offsetof(D2RL::ServerCommands::WarpXYCommand, unitId) == 2);
static_assert(offsetof(D2RL::ServerCommands::WarpXYCommand, x) == 6);
static_assert(offsetof(D2RL::ServerCommands::WarpXYCommand, y) == 8);
static_assert(offsetof(D2RL::ServerCommands::WarpXYCommand, flags) == 10);
static_assert(alignof(D2RL::ServerCommands::CorrectPathCommand) == 1);
static_assert(sizeof(D2RL::ServerCommands::CorrectPathCommand) == 206);
static_assert(D2RL::ServerCommands::CorrectPathCommandSize == 206);
static_assert(offsetof(D2RL::ServerCommands::CorrectPathCommand, start) == 1);
static_assert(offsetof(D2RL::ServerCommands::CorrectPathCommand, pointCount) == 5);
static_assert(offsetof(D2RL::ServerCommands::CorrectPathCommand, points) == 6);
static_assert(alignof(D2RL::ServerCommands::PlaySoundCommand) == 1);
static_assert(sizeof(D2RL::ServerCommands::PlaySoundCommand) == 8);
static_assert(D2RL::ServerCommands::PlaySoundCommandSize == 8);
static_assert(offsetof(D2RL::ServerCommands::PlaySoundCommand, unitType) == 1);
static_assert(offsetof(D2RL::ServerCommands::PlaySoundCommand, unitId) == 2);
static_assert(offsetof(D2RL::ServerCommands::PlaySoundCommand, soundId) == 6);

// The mask names of ServerCommands are the mask names of ClientCommands. The mask
// that holds all game opcodes has exactly the bits 0x00 to 0xAE.
static_assert(std::is_same_v<D2RL::ServerCommands::OpcodeMask, D2RL::ClientCommands::OpcodeMask>);
static_assert(D2RL::ServerCommands::MakeOpcodeMask(0x2B).words[0] == (uint64_t { 1 } << 0x2B));
static_assert(D2RL::ServerCommands::AllGameOpcodes().words[0] == ~uint64_t { 0 });
static_assert(D2RL::ServerCommands::AllGameOpcodes().words[1] == ~uint64_t { 0 });
static_assert(D2RL::ServerCommands::AllGameOpcodes().words[2] == (~uint64_t { 0 } >> 17U)); // 0x80 to 0xAE: 47 bits.
static_assert(D2RL::ServerCommands::AllGameOpcodes().words[3] == 0);
static_assert(D2RL::ServerCommands::HasOpcode(D2RL::ServerCommands::AllGameOpcodes(), 0xAE));
static_assert(!D2RL::ServerCommands::HasOpcode(D2RL::ServerCommands::AllGameOpcodes(), 0xAF));

static_assert(sizeof(D2RL::PanelService) == 160);
static_assert(D2RL::Panels::UiStateRequiredSize == 32);
static_assert(D2RL::Panels::ContainerViewRequiredSize == 32);
static_assert(D2RL::Panels::UiStateEventRequiredSize == 40);
static_assert(D2RL::Panels::UiStateListenerRequiredSize == 32);
static_assert(D2RL::Panels::NpcMenuEventRequiredSize == 16);
static_assert(D2RL::Panels::NpcMenuEntryRegistrationRequiredSize == 48);
static_assert(alignof(D2RL::PanelService) == 8);
static_assert(static_cast<uint32_t>(D2RL::PanelService::Id) == 4);
static_assert(D2RL::PanelService::AbiVersion == 1);
static_assert(offsetof(D2RL::PanelService, serviceSize) == 0);
static_assert(offsetof(D2RL::PanelService, serviceVersion) == 4);
static_assert(offsetof(D2RL::PanelService, registerPanel) == 8);
static_assert(offsetof(D2RL::PanelService, unregisterPanel) == 16);
static_assert(offsetof(D2RL::PanelService, getPanelInfo) == 24);
static_assert(offsetof(D2RL::PanelService, openPanel) == 32);
static_assert(offsetof(D2RL::PanelService, closePanel) == 40);
static_assert(offsetof(D2RL::PanelService, togglePanel) == 48);
static_assert(offsetof(D2RL::PanelService, bindPlayerPageGrid) == 56);
static_assert(offsetof(D2RL::PanelService, registerChildLayout) == 64);
static_assert(offsetof(D2RL::PanelService, unregisterChildLayout) == 72);
static_assert(offsetof(D2RL::PanelService, registerControllerRoute) == 80);
static_assert(offsetof(D2RL::PanelService, unregisterControllerRoute) == 88);
static_assert(offsetof(D2RL::PanelService, getUiState) == 96);
static_assert(offsetof(D2RL::PanelService, getContainerView) == 104);
static_assert(offsetof(D2RL::PanelService, registerUiStateListener) == 112);
static_assert(offsetof(D2RL::PanelService, unregisterUiStateListener) == 120);
static_assert(offsetof(D2RL::PanelService, openStockPanel) == 128);
static_assert(offsetof(D2RL::PanelService, closeStockPanel) == 136);
static_assert(offsetof(D2RL::PanelService, registerNpcMenuEntry) == 144);
static_assert(offsetof(D2RL::PanelService, unregisterNpcMenuEntry) == 152);
static_assert(sizeof(D2RL::Panels::ControllerRouteRegistration) == 32);
static_assert(D2RL::Panels::ControllerRouteRegistrationRequiredSize == 32);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRouteFlags::None) == 0);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRouteFlags::PairWithPlayerInventory) == 1);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::Unknown) == 0);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::AfterPlayerInventory) == 1);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::AfterParty) == 2);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::AfterQuestLog) == 3);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::AfterCharacter) == 4);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::AfterSkillTree) == 5);
static_assert(static_cast<uint32_t>(D2RL::Panels::ControllerRoutePlacement::AfterHirelingInventory) == 6);
static_assert(D2RL::PanelServiceRequiredSize == 96);

static_assert(sizeof(D2RL::ResourceService) == 104);
static_assert(alignof(D2RL::ResourceService) == 8);
static_assert(static_cast<uint32_t>(D2RL::ResourceService::Id) == 2);
static_assert(D2RL::ResourceService::AbiVersion == 1);
static_assert(offsetof(D2RL::ResourceService, serviceSize) == 0);
static_assert(offsetof(D2RL::ResourceService, serviceVersion) == 4);
static_assert(offsetof(D2RL::ResourceService, registerResource) == 8);
static_assert(offsetof(D2RL::ResourceService, unregisterResource) == 16);
static_assert(offsetof(D2RL::ResourceService, getRegistrationInfo) == 24);
static_assert(D2RL::ResourceServiceRequiredSize == 32);
static_assert(D2RL::ResourceServiceRegisterTableRowsFieldEnd == 40);
static_assert(D2RL::ResourceServiceUnregisterTableRowsFieldEnd == 48);
static_assert(D2RL::ResourceServiceRegisterJsonEntriesFieldEnd == 56);
static_assert(D2RL::ResourceServiceUnregisterJsonEntriesFieldEnd == 64);
static_assert(D2RL::ResourceServiceOpenGameFileFieldEnd == 72);
static_assert(D2RL::ResourceServiceGetGameFileSizeFieldEnd == 80);
static_assert(D2RL::ResourceServiceReadGameFileFieldEnd == 88);
static_assert(D2RL::ResourceServiceCloseGameFileFieldEnd == 96);
static_assert(D2RL::ResourceServiceGameFileExistsFieldEnd == 104);
static_assert(static_cast<uint32_t>(D2RL::Resources::Result::WrongThread) == 12);
static_assert(static_cast<uint32_t>(D2RL::Resources::Result::LimitReached) == 13);
static_assert(D2RL::CustomTables::TableRegistrationRequiredSize == 40);
static_assert(D2RL::CustomTables::TableRegistrationExtendsTableFieldEnd == 48);

static_assert(sizeof(D2RL::SharedEventService) == 136);
static_assert(sizeof(D2RL::SharedEvents::ItemTooltipStat) == 12);
static_assert(sizeof(D2RL::SharedEvents::ItemTooltipStatEvent) == 400);
static_assert(offsetof(D2RL::SharedEvents::ItemTooltipStatEvent, stats) == 16);
static_assert(sizeof(D2RL::SharedEvents::ItemTooltipStatListener) == 32);
static_assert(offsetof(D2RL::SharedEventService, registerItemTooltipStatListener) == 120);
static_assert(offsetof(D2RL::SharedEventService, unregisterItemTooltipStatListener) == 128);
static_assert(D2RL::SharedEventServiceRegisterItemTooltipStatListenerFieldEnd == 128);
static_assert(D2RL::SharedEventServiceUnregisterItemTooltipStatListenerFieldEnd == 136);
static_assert(alignof(D2RL::SharedEventService) == 8);
static_assert(static_cast<uint32_t>(D2RL::SharedEventService::Id) == 9);
static_assert(D2RL::SharedEventService::AbiVersion == 1);
static_assert(offsetof(D2RL::SharedEventService, serviceSize) == 0);
static_assert(offsetof(D2RL::SharedEventService, serviceVersion) == 4);
static_assert(offsetof(D2RL::SharedEventService, registerItemTooltipListener) == 8);
static_assert(offsetof(D2RL::SharedEventService, unregisterItemTooltipListener) == 16);
static_assert(offsetof(D2RL::SharedEventService, registerUiMessageListener) == 24);
static_assert(offsetof(D2RL::SharedEventService, unregisterUiMessageListener) == 32);
static_assert(D2RL::SharedEventServiceRequiredSize == 40);
static_assert(offsetof(D2RL::SharedEventService, registerGroundItemLabelListener) == 40);
static_assert(offsetof(D2RL::SharedEventService, unregisterGroundItemLabelListener) == 48);
static_assert(D2RL::SharedEventServiceGroundItemLabelFieldEnd == 56);
static_assert(offsetof(D2RL::SharedEventService, registerItemTooltipEditListener) == 56);
static_assert(offsetof(D2RL::SharedEventService, unregisterItemTooltipEditListener) == 64);
static_assert(D2RL::SharedEventServiceItemTooltipEditFieldEnd == 72);
static_assert(offsetof(D2RL::SharedEventService, registerInteractCandidateListener) == 72);
static_assert(offsetof(D2RL::SharedEventService, unregisterInteractCandidateListener) == 80);
static_assert(D2RL::SharedEventServiceInteractCandidateFieldEnd == 88);
static_assert(offsetof(D2RL::SharedEventService, registerHoverDisplayListener) == 88);
static_assert(offsetof(D2RL::SharedEventService, unregisterHoverDisplayListener) == 96);
static_assert(D2RL::SharedEventServiceHoverDisplayFieldEnd == 104);
static_assert(offsetof(D2RL::SharedEventService, registerSkillTooltipListener) == 104);
static_assert(offsetof(D2RL::SharedEventService, unregisterSkillTooltipListener) == 112);
static_assert(D2RL::SharedEventServiceSkillTooltipFieldEnd == 120);
static_assert(D2RL::SharedEvents::GroundItemLabelEventSize == 96);
static_assert(offsetof(D2RL::SharedEvents::GroundItemLabelEvent, hint) == 56);
static_assert(offsetof(D2RL::SharedEvents::GroundItemLabelEvent, hintLength) == 64);
static_assert(offsetof(D2RL::SharedEvents::GroundItemLabelEvent, hintCapacity) == 68);
static_assert(D2RL::SharedEvents::InteractCandidateEventSize == 112);
static_assert(offsetof(D2RL::SharedEvents::InteractCandidateEvent, score) == 88);
static_assert(offsetof(D2RL::SharedEvents::InteractCandidateEvent, handle) == 96);
static_assert(offsetof(D2RL::SharedEvents::InteractCandidateEvent, heldButtons) == 104);
static_assert(offsetof(D2RL::SharedEvents::InteractCandidateEvent, reserved1) == 108);
static_assert(D2RL::SharedEvents::InteractCandidateEventHeldButtonsFieldEnd == 108);
static_assert(D2RL::SharedEvents::HoverDisplayEventSize == 152);
static_assert(offsetof(D2RL::SharedEvents::HoverDisplayEvent, linesReplacement) == 136);
static_assert(D2RL::SharedEvents::SkillTooltipEventSize == 48);
static_assert(offsetof(D2RL::SharedEvents::SkillTooltipEvent, replacement) == 32);
static_assert(D2RL::SharedEvents::InteractCandidateListenerSize == 32);
static_assert(D2RL::SharedEvents::HoverDisplayListenerSize == 32);
static_assert(D2RL::SharedEvents::SkillTooltipListenerSize == 32);

static_assert(sizeof(D2RL::SkillService) == 56);
static_assert(alignof(D2RL::SkillService) == 8);
static_assert(static_cast<uint32_t>(D2RL::SkillService::Id) == 26);
static_assert(D2RL::SkillService::AbiVersion == 1);
static_assert(offsetof(D2RL::SkillService, getSkillLevel) == 8);
static_assert(offsetof(D2RL::SkillService, getActiveSkills) == 16);
static_assert(offsetof(D2RL::SkillService, forEachSkill) == 24);
static_assert(offsetof(D2RL::SkillService, evaluateSkillCalc) == 32);
static_assert(offsetof(D2RL::SkillService, findSkillCalcField) == 40);
static_assert(offsetof(D2RL::SkillService, evaluateCalc) == 48);
static_assert(D2RL::SkillServiceRequiredSize == 56);
static_assert(D2RL::SkillServiceEvaluateCalcFieldEnd == 56);
static_assert(D2RL::Skills::ActiveSkillsSize == 56);
static_assert(D2RL::Skills::SkillEntrySize == 32);
static_assert(D2RL::Skills::NoSkill == 0xFFFFFFFFU);
static_assert(D2RL::Skills::SkillFromItem == 1U && D2RL::Skills::SkillHasCharges == 2U);
static_assert(static_cast<uint32_t>(D2RL::Skills::LevelKind::Effective) == 1);
static_assert(static_cast<uint32_t>(D2RL::Skills::SkillCalcField::PrgCalc1) == 1);
static_assert(static_cast<uint32_t>(D2RL::Skills::SkillCalcField::AuraRangeCalc) == 5);
static_assert(static_cast<uint32_t>(D2RL::Skills::SkillCalcField::PetMax) == 26);
static_assert(static_cast<uint32_t>(D2RL::Skills::SkillCalcField::Calc1) == 37);
static_assert(static_cast<uint32_t>(D2RL::Skills::SkillCalcField::ELenSymPerCalc) == 53);

static_assert(sizeof(D2RL::PluginDataService) == 72);
static_assert(alignof(D2RL::PluginDataService) == 8);
static_assert(static_cast<uint32_t>(D2RL::PluginDataService::Id) == 27);
static_assert(D2RL::PluginDataService::AbiVersion == 1);
static_assert(offsetof(D2RL::PluginDataService, setData) == 8);
static_assert(offsetof(D2RL::PluginDataService, unregisterDataChangedListener) == 64);
static_assert(D2RL::PluginDataServiceRequiredSize == 72);
static_assert(D2RL::PluginDataServiceUnregisterDataChangedListenerFieldEnd == 72);
static_assert(static_cast<uint32_t>(D2RL::PluginData::Result::CallbackFault) == 10);
static_assert(static_cast<uint32_t>(D2RL::PluginData::Scope::Shared) == 1 && static_cast<uint32_t>(D2RL::PluginData::Scope::Unit) == 4);
static_assert(D2RL::PluginData::TargetSize == 24 && D2RL::PluginData::CharacterDataEventSize == 24);
static_assert(D2RL::PluginData::CharacterDataListenerSize == 32 && D2RL::PluginData::DataChangedListenerSize == 32);
static_assert(D2RL::PluginData::DataChangedEventSize == 48);
static_assert(D2RL::PluginData::SendToClients == 1U && D2RL::PluginData::DataChangedRemoved == 1U);
static_assert(D2RL::PluginData::CharacterDataSaveMismatch == 1U && D2RL::PluginData::CharacterDataDamaged == 2U && D2RL::PluginData::CharacterDataNoFile == 4U);

static_assert(static_cast<uint32_t>(D2RL::SoundService::Id) == 29);
static_assert(D2RL::SoundService::AbiVersion == 1);
static_assert(D2RL::SoundServiceRequiredSize == 56 && alignof(D2RL::SoundService) == 8);
static_assert(D2RL::SoundServicePlaySoundFieldEnd == 16);
static_assert(D2RL::SoundServiceSetSoundVolumeFieldEnd == 24);
static_assert(D2RL::SoundServiceStopSoundFieldEnd == 32);
static_assert(D2RL::SoundServicePlayUnitSoundFieldEnd == 40);
static_assert(D2RL::SoundServiceRegisterSoundListenerFieldEnd == 48);
static_assert(D2RL::SoundServiceUnregisterSoundListenerFieldEnd == 56);
static_assert(D2RL::Sounds::SoundRequestSize == 40 && alignof(D2RL::Sounds::SoundRequest) == 8);
static_assert(D2RL::Sounds::SoundEventSize == 24 && alignof(D2RL::Sounds::SoundEvent) == 8);
static_assert(D2RL::Sounds::SoundListenerSize == 32 && alignof(D2RL::Sounds::SoundListener) == 8);
static_assert(sizeof(D2RL::Sounds::SoundInstance) == 8 && D2RL::Sounds::InvalidSoundInstance == 0);
static_assert(sizeof(D2RL::Sounds::ListenerHandle) == 8 && D2RL::Sounds::InvalidHandle == 0);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::Success) == 0);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::InvalidArgument) == 1);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::Unavailable) == 2);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::WrongThread) == 3);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::NotAuthoritative) == 4);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::NotFound) == 5);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::OwnerInactive) == 6);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::CallbackFault) == 7);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::LimitReached) == 8);
static_assert(static_cast<uint32_t>(D2RL::Sounds::Result::Busy) == 9);
static_assert(static_cast<uint32_t>(D2RL::Sounds::SoundKind::Row) == 0);
static_assert(static_cast<uint32_t>(D2RL::Sounds::SoundKind::Name) == 1);
static_assert(static_cast<uint32_t>(D2RL::Sounds::SoundKind::ClassVoice) == 2);
static_assert(static_cast<uint32_t>(D2RL::Sounds::ClassVoice::Impossible) == 0);
static_assert(static_cast<uint32_t>(D2RL::Sounds::ClassVoice::CantUseYet) == 1);
static_assert(static_cast<uint32_t>(D2RL::Sounds::ClassVoice::NeedMana) == 2);
static_assert(static_cast<uint32_t>(D2RL::Sounds::ClassVoice::NeedKey) == 3);
static_assert(static_cast<uint32_t>(D2RL::Sounds::ClassVoice::CantCarry) == 4);
static_assert(static_cast<uint32_t>(D2RL::Sounds::ClassVoice::NotInTown) == 5);
static_assert(static_cast<uint32_t>(D2RL::Sounds::SoundDecision::Native) == 0);
static_assert(static_cast<uint32_t>(D2RL::Sounds::SoundDecision::Mute) == 1);

using D2RL::GameFunctionService;
namespace GameFunctions = D2RL::GameFunctions;

static_assert(static_cast<uint32_t>(GameFunctionService::Id) == 30);
static_assert(GameFunctionService::AbiVersion == 1);
static_assert(D2RL::GameFunctionServiceRequiredSize == 152 && alignof(GameFunctionService) == 8);
static_assert(D2RL::GameFunctionServiceRegisterSkillFunctionFieldEnd == 16);
static_assert(D2RL::GameFunctionServiceRegisterMissileFunctionFieldEnd == 24);
static_assert(D2RL::GameFunctionServiceRegisterObjectFunctionFieldEnd == 32);
static_assert(D2RL::GameFunctionServiceRegisterItemEffectFunctionFieldEnd == 40);
static_assert(D2RL::GameFunctionServiceRegisterMonsterAiFunctionFieldEnd == 48);
static_assert(D2RL::GameFunctionServiceRegisterSkillDescriptionFunctionFieldEnd == 56);
static_assert(D2RL::GameFunctionServiceEvaluateMissileCalcFieldEnd == 64);
static_assert(D2RL::GameFunctionServiceBindFunctionToRowFieldEnd == 72);
static_assert(D2RL::GameFunctionServiceCallPreviousFunctionFieldEnd == 80);
static_assert(D2RL::GameFunctionServiceCallStockFunctionFieldEnd == 88);
static_assert(D2RL::GameFunctionServiceForEachFunctionFieldEnd == 96);
static_assert(D2RL::GameFunctionServiceAiAttackFieldEnd == 104);
static_assert(D2RL::GameFunctionServiceAiUseSkillFieldEnd == 112);
static_assert(D2RL::GameFunctionServiceAiMoveToFieldEnd == 120);
static_assert(D2RL::GameFunctionServiceAiFleeFieldEnd == 128);
static_assert(D2RL::GameFunctionServiceAiIdleFieldEnd == 136);
static_assert(D2RL::GameFunctionServiceUnbindFunctionFromRowFieldEnd == 144);
static_assert(D2RL::GameFunctionServiceGetRowBindingInfoFieldEnd == 152);
static_assert(D2RL::GameFunctionServiceWrapMonsterAiFieldEnd == 160);
static_assert(D2RL::GameFunctionServiceUnwrapMonsterAiFieldEnd == sizeof(GameFunctionService));
static_assert(GameFunctions::MonsterAiWrapRegistrationSize == 40);
static_assert(offsetof(GameFunctions::MonsterAiWrapRegistration, callback) == 24);
static_assert(std::is_same_v<GameFunctions::MonsterAiWrapper, void(__cdecl*)(const D2RL::PluginContext*, uint32_t, const GameFunctions::MonsterAiCall*, void*) noexcept>);

static_assert(GameFunctions::SkillFunctionRegistrationSize == 40);
static_assert(GameFunctions::MissileFunctionRegistrationSize == 40);
static_assert(GameFunctions::ObjectFunctionRegistrationSize == 40);
static_assert(GameFunctions::ItemEffectFunctionRegistrationSize == 40);
static_assert(GameFunctions::MonsterAiFunctionRegistrationSize == 40);
static_assert(GameFunctions::SkillDescriptionFunctionRegistrationSize == 40);
static_assert(offsetof(GameFunctions::SkillFunctionRegistration, name) == 16);
static_assert(offsetof(GameFunctions::SkillFunctionRegistration, callback) == 24);
static_assert(offsetof(GameFunctions::ObjectFunctionRegistration, initCallback) == 24);
static_assert(offsetof(GameFunctions::ObjectFunctionRegistration, operateCallback) == 24);
static_assert(offsetof(GameFunctions::MonsterAiFunctionRegistration, targetSearch) == 12);
static_assert(offsetof(GameFunctions::SkillCall, nativeGame) == 64);
static_assert(offsetof(GameFunctions::SkillCall, nativeCaster) == 72);
static_assert(offsetof(GameFunctions::SkillCall, nativeTarget) == 80);
static_assert(GameFunctions::SkillCallNativeFieldEnd == 88 && GameFunctions::SkillCallSize == 88);
static_assert(offsetof(GameFunctions::MissileCall, nativeGame) == 56);
static_assert(offsetof(GameFunctions::MissileCall, nativeMissile) == 64);
static_assert(offsetof(GameFunctions::MissileCall, nativeOwner) == 72);
static_assert(offsetof(GameFunctions::MissileCall, nativeTarget) == 80);
static_assert(GameFunctions::MissileCallNativeFieldEnd == 88 && GameFunctions::MissileCallSize == 88);
static_assert(GameFunctions::ObjectInitCallSize == 32 && GameFunctions::ObjectOperateCallSize == 32);
static_assert(GameFunctions::ItemEffectCallSize == 48 && GameFunctions::MonsterAiCallSize == 64);
static_assert(GameFunctions::SkillDescriptionCallSize == 56 && GameFunctions::SkillDescriptionTextCapacity == 1'024);
static_assert(offsetof(GameFunctions::SkillCall, call) == 8);
static_assert(offsetof(GameFunctions::SkillCall, castId) == 48);
static_assert(offsetof(GameFunctions::MissileCall, hitId) == 48);
static_assert(offsetof(GameFunctions::ItemEffectCall, hitId) == 40);

static_assert(GameFunctions::BindFunctionRequestSize == 32 && GameFunctions::RowBindingInfoSize == 12);
static_assert(GameFunctions::NoRow == UINT32_MAX);
static_assert(GameFunctions::InvalidFunctionHandle == 0 && GameFunctions::InvalidRowBindingHandle == 0);
static_assert(static_cast<uint32_t>(GameFunctions::RowBindingState::Pending) == 0);
static_assert(static_cast<uint32_t>(GameFunctions::RowBindingState::Active) == 1);
static_assert(static_cast<uint32_t>(GameFunctions::RowBindingState::RowNotFound) == 2);
static_assert(static_cast<uint32_t>(GameFunctions::RowBindingState::CellTaken) == 3);
static_assert(static_cast<uint32_t>(GameFunctions::RowCell::SrvDoFunc) == 0 && static_cast<uint32_t>(GameFunctions::RowCell::CltDoFunc) == 0);
static_assert(static_cast<uint32_t>(GameFunctions::RowCell::ItemEventFunc1) == 1 && static_cast<uint32_t>(GameFunctions::RowCell::ItemEventFunc2) == 2);
static_assert(static_cast<uint32_t>(GameFunctions::RowCell::DescLine1) == 1 && static_cast<uint32_t>(GameFunctions::RowCell::DescLine6) == 6);
static_assert(static_cast<uint32_t>(GameFunctions::RowCell::Dsc2Line1) == 7 && static_cast<uint32_t>(GameFunctions::RowCell::Dsc2Line5) == 11);
static_assert(static_cast<uint32_t>(GameFunctions::RowCell::Dsc3Line1) == 12 && static_cast<uint32_t>(GameFunctions::RowCell::Dsc3Line7) == 18);
static_assert(static_cast<uint32_t>(GameFunctions::MonsterAiTargetSearch::None) == 0 && static_cast<uint32_t>(GameFunctions::MonsterAiTargetSearch::Stock) == 2);
static_assert(static_cast<uint32_t>(GameFunctions::Result::Unsupported) == 2);
static_assert(static_cast<uint32_t>(GameFunctions::Result::NotFound) == 3);
static_assert(static_cast<uint32_t>(GameFunctions::Result::OwnerMismatch) == 5);
static_assert(static_cast<uint32_t>(GameFunctions::Result::AlreadyExists) == 7);
static_assert(static_cast<uint32_t>(GameFunctions::Result::AlreadyBound) == 8);
static_assert(static_cast<uint32_t>(GameFunctions::Result::Busy) == 13);

static_assert(std::is_same_v<GameFunctions::CallResult, uint32_t>);
static_assert(std::is_same_v<GameFunctions::InvocationToken, const GameFunctions::Invocation*>);
static_assert(!std::is_convertible_v<uint64_t, GameFunctions::InvocationToken>);
static_assert(std::is_same_v<decltype(GameFunctionService::bindFunctionToRow),
	GameFunctions::Result(__cdecl*)(const D2RL::PluginContext*, const GameFunctions::BindFunctionRequest*, GameFunctions::RowBindingHandle*) noexcept>);
static_assert(std::is_same_v<decltype(GameFunctionService::callPreviousFunction), GameFunctions::Result(__cdecl*)(const D2RL::PluginContext*, GameFunctions::InvocationToken, uint32_t*) noexcept>);
static_assert(
	std::is_same_v<decltype(GameFunctionService::callStockFunction), GameFunctions::Result(__cdecl*)(const D2RL::PluginContext*, GameFunctions::InvocationToken, uint32_t, uint32_t*) noexcept>);
static_assert(std::is_same_v<decltype(GameFunctionService::getRowBindingInfo),
	GameFunctions::Result(__cdecl*)(const D2RL::PluginContext*, GameFunctions::RowBindingHandle, D2RL::DataTables::Bank, GameFunctions::RowBindingInfo*) noexcept>);
static_assert(std::is_same_v<decltype(GameFunctionService::aiUseSkill),
	GameFunctions::Result(__cdecl*)(const D2RL::PluginContext*, GameFunctions::InvocationToken, uint32_t, D2RL::UnitHandle, int32_t, int32_t) noexcept>);
static_assert(std::is_same_v<GameFunctions::SkillDescriptionCallback, bool(__cdecl*)(const D2RL::PluginContext*, GameFunctions::SkillDescriptionCall*, void*) noexcept>);

static_assert(sizeof(D2RL::ThreadService) == 64);
static_assert(alignof(D2RL::ThreadService) == 8);
static_assert(static_cast<uint32_t>(D2RL::ThreadService::Id) == 13);
static_assert(D2RL::ThreadService::AbiVersion == 1);
static_assert(offsetof(D2RL::ThreadService, serviceSize) == 0);
static_assert(offsetof(D2RL::ThreadService, serviceVersion) == 4);
static_assert(offsetof(D2RL::ThreadService, runOnUiThread) == 8);
static_assert(offsetof(D2RL::ThreadService, runOnGameThread) == 16);
static_assert(D2RL::ThreadServiceRequiredSize == 24);
static_assert(offsetof(D2RL::ThreadService, registerHostFrameCallback) == 24);
static_assert(offsetof(D2RL::ThreadService, registerClientUpdateCallback) == 32);
static_assert(offsetof(D2RL::ThreadService, unregisterCallback) == 40);
static_assert(offsetof(D2RL::ThreadService, runOnGameThreadAfter) == 48);
static_assert(offsetof(D2RL::ThreadService, runOnUiThreadAfter) == 56);
static_assert(D2RL::ThreadServiceRunOnUiThreadAfterFieldEnd == 64);
static_assert(static_cast<uint32_t>(D2RL::Threads::Result::CallbackFault) == 5);
static_assert(static_cast<uint32_t>(D2RL::Threads::Result::LimitReached) == 6);
static_assert(static_cast<uint32_t>(D2RL::Threads::Result::NotFound) == 7);
static_assert(static_cast<uint32_t>(D2RL::Threads::Result::OwnerMismatch) == 8);
static_assert(sizeof(D2RL::Threads::HostFrameCallbackRegistration) == 40);
static_assert(sizeof(D2RL::Threads::ClientUpdateCallbackRegistration) == 40);

static_assert(sizeof(D2RL::UnitService) == 144);
static_assert(alignof(D2RL::UnitService) == 8);
static_assert(static_cast<uint32_t>(D2RL::UnitService::Id) == 25);
static_assert(D2RL::UnitService::AbiVersion == 1);
static_assert(offsetof(D2RL::UnitService, handleFromIdentity) == 8);
static_assert(offsetof(D2RL::UnitService, handleFromPlayer) == 16);
static_assert(offsetof(D2RL::UnitService, handleFromItem) == 24);
static_assert(offsetof(D2RL::UnitService, handleFromNative) == 32);
static_assert(offsetof(D2RL::UnitService, toPlayerHandle) == 40);
static_assert(offsetof(D2RL::UnitService, toItemHandle) == 48);
static_assert(offsetof(D2RL::UnitService, getUnitInfo) == 56);
static_assert(offsetof(D2RL::UnitService, getPlayerInfo) == 64);
static_assert(offsetof(D2RL::UnitService, getMonsterInfo) == 72);
static_assert(offsetof(D2RL::UnitService, getLocalPlayer) == 80);
static_assert(offsetof(D2RL::UnitService, forEachPlayer) == 88);
static_assert(offsetof(D2RL::UnitService, forEachUnit) == 96);
static_assert(offsetof(D2RL::UnitService, getSessionInfo) == 104);
static_assert(offsetof(D2RL::UnitService, rollUnitRandom) == 112);
static_assert(D2RL::UnitServiceRequiredSize == 120);
static_assert(offsetof(D2RL::UnitService, isMonsterOfType) == 120);
static_assert(D2RL::UnitServiceIsMonsterOfTypeFieldEnd == 128);
static_assert(offsetof(D2RL::UnitService, withNativePlayer) == 128);
static_assert(D2RL::UnitServiceWithNativePlayerFieldEnd == 136);
static_assert(offsetof(D2RL::UnitService, withNativeUnit) == 136);
static_assert(D2RL::UnitServiceWithNativeUnitFieldEnd == 144);
static_assert(std::is_same_v<D2RL::Units::NativeUnitCallback, void(__cdecl*)(const D2RL::PluginContext*, D2RL::Native::Game*, D2RL::Native::Unit*, void*) noexcept>);
static_assert(
	std::is_same_v<decltype(D2RL::UnitService::withNativeUnit), D2RL::Units::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::UnitHandle, D2RL::Units::NativeUnitCallback, void*) noexcept>);
static_assert(std::is_same_v<D2RL::Units::NativePlayerCallback, void(__cdecl*)(const D2RL::PluginContext*, D2RL::Native::Game*, D2RL::Native::Unit*, void*) noexcept>);
static_assert(
	std::is_same_v<decltype(D2RL::UnitService::withNativePlayer), D2RL::Units::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::PlayerHandle, D2RL::Units::NativePlayerCallback, void*) noexcept>);
static_assert(D2RL::Units::InvalidUnitId == D2RL::Lifecycle::InvalidUnitId);
static_assert(D2RL::UnitServiceRollUnitRandomFieldEnd == 120);
static_assert(D2RL::Units::UnitInfoSize == 72);
static_assert(D2RL::Units::PlayerInfoSize == 112);
static_assert(D2RL::Units::MonsterInfoRequiredSize == 16);
static_assert(D2RL::Units::MonsterInfoUniqueModifiersFieldEnd == 25);
static_assert(D2RL::Units::MonsterInfoHirelingActFieldEnd == 32);
static_assert(D2RL::Units::MonsterInfoSize == 32);
static_assert(D2RL::Units::UnitQuerySize == 48);
static_assert(offsetof(D2RL::Units::UnitQuery, flags) == 4);
static_assert(D2RL::Units::SkipPlayerHelpers == 0x01U);
static_assert(D2RL::Units::SessionInfoSize == 40);
static_assert(static_cast<uint32_t>(D2RL::Units::Result::WrongThread) == 3);
static_assert(static_cast<uint32_t>(D2RL::Units::Result::StaleHandle) == 4);
static_assert(static_cast<uint32_t>(D2RL::Units::Result::OwnerMismatch) == 10);
static_assert(static_cast<uint32_t>(D2RL::Units::Visit::Stop) == 1);
static_assert(static_cast<uint32_t>(D2RL::Units::SessionRole::MultiplayerClient) == 3);

static_assert(sizeof(D2RL::StatService) == 152);
static_assert(static_cast<uint32_t>(D2RL::StatService::Id) == 24);
static_assert(D2RL::StatService::AbiVersion == 1);
static_assert(D2RL::StatServiceRequiredSize == 48);
static_assert(offsetof(D2RL::StatService, setUnitStat) == 40);
static_assert(
	std::is_same_v<D2RL::Stats::ReadUnitStatFn, D2RL::Stats::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::Native::Unit*, uint32_t, uint32_t, D2RL::Stats::ValueKind, int32_t*) noexcept>);
static_assert(std::is_same_v<D2RL::Stats::RefreshUnitStatFn, D2RL::Stats::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::Native::Unit*, uint32_t) noexcept>);
static_assert(std::is_same_v<D2RL::Stats::SetUnitStatFn, D2RL::Stats::Result(__cdecl*)(const D2RL::PluginContext*, D2RL::Native::Unit*, uint32_t, uint32_t, int32_t) noexcept>);
static_assert(std::is_same_v<decltype(D2RL::Stats::StatRuleEvent::ownerUnit), D2RL::Native::Unit*>);
static_assert(offsetof(D2RL::StatService, readStat) == 48);
static_assert(offsetof(D2RL::StatService, readVitals) == 56);
static_assert(offsetof(D2RL::StatService, forEachStat) == 64);
static_assert(offsetof(D2RL::StatService, refreshStat) == 72);
static_assert(offsetof(D2RL::StatService, setStat) == 80);
static_assert(offsetof(D2RL::StatService, addStat) == 88);
static_assert(offsetof(D2RL::StatService, hasState) == 96);
static_assert(offsetof(D2RL::StatService, forEachState) == 104);
static_assert(offsetof(D2RL::StatService, getStateInfo) == 112);
static_assert(offsetof(D2RL::StatService, readStateStat) == 120);
static_assert(offsetof(D2RL::StatService, forEachStatList) == 128);
static_assert(offsetof(D2RL::StatService, readListStat) == 136);
static_assert(offsetof(D2RL::StatService, forEachListStat) == 144);
static_assert(D2RL::StatServiceReadStatFieldEnd == 56);
static_assert(D2RL::StatServiceForEachListStatFieldEnd == 152);
static_assert(D2RL::Stats::StatVitalsSize == 32);
static_assert(D2RL::Stats::StatListInfoSize == 56);
static_assert(D2RL::Stats::StatListInfoRequiredSize == 48);
static_assert(offsetof(D2RL::Stats::StatListInfo, listId) == 48);
static_assert(D2RL::Stats::StatListInfoListIdFieldEnd == 56);

// CombatService: the tail after registerDamageListener (offset 64) and the struct tails.
static_assert(sizeof(D2RL::CombatService) == 336);
static_assert(static_cast<uint32_t>(D2RL::CombatService::Id) == 23);
static_assert(D2RL::CombatService::AbiVersion == 1);
static_assert(D2RL::CombatServiceRequiredSize == 72);
static_assert(offsetof(D2RL::CombatService, registerDamageListener) == 64);
static_assert(offsetof(D2RL::CombatService, registerHitRollListener) == 72);
static_assert(offsetof(D2RL::CombatService, registerDamageBuildListener) == 80);
static_assert(offsetof(D2RL::CombatService, registerMitigationListener) == 88);
static_assert(offsetof(D2RL::CombatService, registerHitListener) == 96);
static_assert(offsetof(D2RL::CombatService, registerHitResultListener) == 104);
static_assert(offsetof(D2RL::CombatService, getEffectiveResistance) == 112);
static_assert(offsetof(D2RL::CombatService, applyDamage) == 120);
static_assert(offsetof(D2RL::CombatService, registerLifeTickListener) == 128);
static_assert(offsetof(D2RL::CombatService, registerUnitDeathListener) == 136);
static_assert(offsetof(D2RL::CombatService, registerUnitKilledListener) == 144);
static_assert(offsetof(D2RL::CombatService, registerTimedStateEndListener) == 152);
static_assert(offsetof(D2RL::CombatService, applyTimedState) == 160);
static_assert(offsetof(D2RL::CombatService, endTimedState) == 168);
static_assert(offsetof(D2RL::CombatService, setTimedStateExpiry) == 176);
static_assert(offsetof(D2RL::CombatService, setTimedStateStat) == 184);
static_assert(D2RL::CombatServiceRegisterHitRollListenerFieldEnd == 80);
static_assert(D2RL::CombatServiceSetTimedStateStatFieldEnd == 192);
static_assert(offsetof(D2RL::CombatService, registerAuraTickListener) == 192);
static_assert(offsetof(D2RL::CombatService, startAura) == 200);
static_assert(offsetof(D2RL::CombatService, stopAura) == 208);
static_assert(D2RL::CombatServiceRegisterAuraTickListenerFieldEnd == 200);
static_assert(D2RL::CombatServiceStartAuraFieldEnd == 208);
static_assert(D2RL::CombatServiceStopAuraFieldEnd == 216);
static_assert(offsetof(D2RL::CombatService, registerSkillUseListener) == 216);
static_assert(offsetof(D2RL::CombatService, registerSkillStartListener) == 224);
static_assert(offsetof(D2RL::CombatService, registerSkillDoListener) == 232);
static_assert(offsetof(D2RL::CombatService, registerSkillResultListener) == 240);
static_assert(offsetof(D2RL::CombatService, castSkill) == 248);
static_assert(D2RL::CombatServiceRegisterSkillUseListenerFieldEnd == 224);
static_assert(D2RL::CombatServiceRegisterSkillStartListenerFieldEnd == 232);
static_assert(D2RL::CombatServiceRegisterSkillDoListenerFieldEnd == 240);
static_assert(D2RL::CombatServiceRegisterSkillResultListenerFieldEnd == 248);
static_assert(D2RL::CombatServiceCastSkillFieldEnd == 256);
static_assert(offsetof(D2RL::CombatService, getSkillCooldown) == 256);
static_assert(offsetof(D2RL::CombatService, setSkillCooldown) == 264);
static_assert(offsetof(D2RL::CombatService, registerSkillCooldownListener) == 272);
static_assert(offsetof(D2RL::CombatService, registerActiveSkillListener) == 280);
static_assert(offsetof(D2RL::CombatService, setActiveSkill) == 288);
static_assert(offsetof(D2RL::CombatService, changeSkillRank) == 296);
static_assert(offsetof(D2RL::CombatService, registerMissileCreateListener) == 304);
static_assert(offsetof(D2RL::CombatService, createMissile) == 312);
static_assert(D2RL::CombatServiceGetSkillCooldownFieldEnd == 264);
static_assert(D2RL::CombatServiceSetSkillCooldownFieldEnd == 272);
static_assert(D2RL::CombatServiceRegisterSkillCooldownListenerFieldEnd == 280);
static_assert(D2RL::CombatServiceRegisterActiveSkillListenerFieldEnd == 288);
static_assert(D2RL::CombatServiceSetActiveSkillFieldEnd == 296);
static_assert(D2RL::CombatServiceChangeSkillRankFieldEnd == 304);
static_assert(D2RL::CombatServiceRegisterMissileCreateListenerFieldEnd == 312);
static_assert(D2RL::CombatServiceCreateMissileFieldEnd == 320);
static_assert(offsetof(D2RL::CombatService, registerMissileCollisionListener) == 320);
static_assert(D2RL::CombatServiceRegisterMissileCollisionListenerFieldEnd == 328);
static_assert(offsetof(D2RL::CombatService, createMissileWithOverrides) == 328);
static_assert(D2RL::CombatServiceCreateMissileWithOverridesFieldEnd == 336);
static_assert(D2RL::CombatServiceSize == 336);
static_assert(D2RL::Combat::MissileCollisionEventSize == 40);
static_assert(D2RL::Combat::MissileCollisionListenerSize == 32);
static_assert(static_cast<uint32_t>(D2RL::Combat::MissileCollisionAction::Continue) == 0);
static_assert(static_cast<uint32_t>(D2RL::Combat::MissileCollisionAction::Skip) == 1);
static_assert(sizeof(D2RL::Combat::MissileDamageRange) == 8);
static_assert(D2RL::Combat::MissileOverridesSize == 80);
static_assert(D2RL::Combat::MissileOverridePoison == (1U << 5));
static_assert(D2RL::Combat::MissileOverrideBurn == (1U << 6));
static_assert(D2RL::Combat::MissileOverrideLifetimeFrames == (1U << 10));
static_assert(D2RL::Combat::SkillEventCanSkip == (1U << 2));
static_assert(static_cast<uint32_t>(D2RL::Combat::MissileCreateAction::Native) == 0);
static_assert(static_cast<uint32_t>(D2RL::Combat::MissileCreateAction::Skip) == 1);
static_assert(D2RL::Combat::MissileCreateEventSize == 64);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, structSize) == 0);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, flags) == 4);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, owner) == 8);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, targetUnit) == 16);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, missileId) == 24);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, skillId) == 28);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, level) == 32);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, x) == 36);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, y) == 40);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, targetX) == 44);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, targetY) == 48);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, action) == 52);
static_assert(offsetof(D2RL::Combat::MissileCreateEvent, castId) == 56);
static_assert(D2RL::Combat::MissileCreateListenerSize == 32);
static_assert(offsetof(D2RL::Combat::MissileCreateListener, structSize) == 0);
static_assert(offsetof(D2RL::Combat::MissileCreateListener, flags) == 4);
static_assert(offsetof(D2RL::Combat::MissileCreateListener, priority) == 8);
static_assert(offsetof(D2RL::Combat::MissileCreateListener, reserved) == 12);
static_assert(offsetof(D2RL::Combat::MissileCreateListener, callback) == 16);
static_assert(offsetof(D2RL::Combat::MissileCreateListener, userData) == 24);
static_assert(D2RL::Combat::MissileRequestSize == 56);
static_assert(offsetof(D2RL::Combat::MissileRequest, structSize) == 0);
static_assert(offsetof(D2RL::Combat::MissileRequest, flags) == 4);
static_assert(offsetof(D2RL::Combat::MissileRequest, owner) == 8);
static_assert(offsetof(D2RL::Combat::MissileRequest, targetUnit) == 16);
static_assert(offsetof(D2RL::Combat::MissileRequest, missileId) == 24);
static_assert(offsetof(D2RL::Combat::MissileRequest, skillId) == 28);
static_assert(offsetof(D2RL::Combat::MissileRequest, level) == 32);
static_assert(offsetof(D2RL::Combat::MissileRequest, x) == 36);
static_assert(offsetof(D2RL::Combat::MissileRequest, y) == 40);
static_assert(offsetof(D2RL::Combat::MissileRequest, targetX) == 44);
static_assert(offsetof(D2RL::Combat::MissileRequest, targetY) == 48);
static_assert(D2RL::Combat::ProcCastEventSize == 152);
static_assert(offsetof(D2RL::Combat::ProcCastEvent, castId) == 128);
static_assert(offsetof(D2RL::Combat::ProcCastEvent, parentCastId) == 136);
static_assert(offsetof(D2RL::Combat::ProcCastEvent, hitId) == 144);
static_assert(D2RL::Combat::ProcCastEventCastIdFieldEnd == 136);
static_assert(D2RL::Combat::ProcCastEventParentCastIdFieldEnd == 144);
static_assert(D2RL::Combat::ProcCastEventHitIdFieldEnd == 152);

using D2RL::Combat::CastSkillRequest;
using D2RL::Combat::CastSkillResult;
using D2RL::Combat::SkillCastIdentity;
using D2RL::Combat::SkillDoEvent;
using D2RL::Combat::SkillDoListener;
using D2RL::Combat::SkillResultEvent;
using D2RL::Combat::SkillResultListener;
using D2RL::Combat::SkillStartEvent;
using D2RL::Combat::SkillStartListener;
using D2RL::Combat::SkillUseEvent;
using D2RL::Combat::SkillUseListener;

static_assert(sizeof(SkillUseEvent) == 40);
static_assert(offsetof(SkillUseEvent, structSize) == 0);
static_assert(offsetof(SkillUseEvent, flags) == 4);
static_assert(offsetof(SkillUseEvent, unit) == 8);
static_assert(offsetof(SkillUseEvent, skillId) == 16);
static_assert(offsetof(SkillUseEvent, level) == 20);
static_assert(offsetof(SkillUseEvent, ownerItem) == 24);
static_assert(offsetof(SkillUseEvent, nativeError) == 32);
static_assert(offsetof(SkillUseEvent, action) == 36);
static_assert(sizeof(SkillCastIdentity) == 64);
static_assert(offsetof(SkillCastIdentity, castId) == 0);
static_assert(offsetof(SkillCastIdentity, parentCastId) == 8);
static_assert(offsetof(SkillCastIdentity, caster) == 16);
static_assert(offsetof(SkillCastIdentity, ownerItem) == 24);
static_assert(offsetof(SkillCastIdentity, targetUnit) == 32);
static_assert(offsetof(SkillCastIdentity, targetX) == 40);
static_assert(offsetof(SkillCastIdentity, targetY) == 44);
static_assert(offsetof(SkillCastIdentity, skillId) == 48);
static_assert(offsetof(SkillCastIdentity, level) == 52);
static_assert(offsetof(SkillCastIdentity, source) == 56);
static_assert(offsetof(SkillCastIdentity, reserved) == 60);
static_assert(sizeof(SkillStartEvent) == 80);
static_assert(offsetof(SkillStartEvent, structSize) == 0);
static_assert(offsetof(SkillStartEvent, flags) == 4);
static_assert(offsetof(SkillStartEvent, cast) == 8);
static_assert(offsetof(SkillStartEvent, action) == 72);
static_assert(offsetof(SkillStartEvent, reserved) == 76);
static_assert(sizeof(SkillDoEvent) == 80);
static_assert(offsetof(SkillDoEvent, structSize) == 0);
static_assert(offsetof(SkillDoEvent, flags) == 4);
static_assert(offsetof(SkillDoEvent, cast) == 8);
static_assert(offsetof(SkillDoEvent, action) == 72);
static_assert(offsetof(SkillDoEvent, reserved) == 76);
static_assert(sizeof(SkillResultEvent) == 80);
static_assert(offsetof(SkillResultEvent, structSize) == 0);
static_assert(offsetof(SkillResultEvent, flags) == 4);
static_assert(offsetof(SkillResultEvent, cast) == 8);
static_assert(offsetof(SkillResultEvent, outcome) == 72);
static_assert(offsetof(SkillResultEvent, reserved) == 76);
static_assert(sizeof(SkillUseListener) == 32);
static_assert(offsetof(SkillUseListener, structSize) == 0);
static_assert(offsetof(SkillUseListener, flags) == 4);
static_assert(offsetof(SkillUseListener, priority) == 8);
static_assert(offsetof(SkillUseListener, reserved) == 12);
static_assert(offsetof(SkillUseListener, callback) == 16);
static_assert(offsetof(SkillUseListener, userData) == 24);
static_assert(sizeof(SkillStartListener) == 32);
static_assert(offsetof(SkillStartListener, structSize) == 0);
static_assert(offsetof(SkillStartListener, flags) == 4);
static_assert(offsetof(SkillStartListener, priority) == 8);
static_assert(offsetof(SkillStartListener, reserved) == 12);
static_assert(offsetof(SkillStartListener, callback) == 16);
static_assert(offsetof(SkillStartListener, userData) == 24);
static_assert(sizeof(SkillDoListener) == 32);
static_assert(offsetof(SkillDoListener, structSize) == 0);
static_assert(offsetof(SkillDoListener, flags) == 4);
static_assert(offsetof(SkillDoListener, priority) == 8);
static_assert(offsetof(SkillDoListener, reserved) == 12);
static_assert(offsetof(SkillDoListener, callback) == 16);
static_assert(offsetof(SkillDoListener, userData) == 24);
static_assert(sizeof(SkillResultListener) == 32);
static_assert(offsetof(SkillResultListener, structSize) == 0);
static_assert(offsetof(SkillResultListener, flags) == 4);
static_assert(offsetof(SkillResultListener, priority) == 8);
static_assert(offsetof(SkillResultListener, reserved) == 12);
static_assert(offsetof(SkillResultListener, callback) == 16);
static_assert(offsetof(SkillResultListener, userData) == 24);
static_assert(sizeof(CastSkillRequest) == 40);
static_assert(offsetof(CastSkillRequest, structSize) == 0);
static_assert(offsetof(CastSkillRequest, flags) == 4);
static_assert(offsetof(CastSkillRequest, caster) == 8);
static_assert(offsetof(CastSkillRequest, targetUnit) == 16);
static_assert(offsetof(CastSkillRequest, targetX) == 24);
static_assert(offsetof(CastSkillRequest, targetY) == 28);
static_assert(offsetof(CastSkillRequest, skillId) == 32);
static_assert(offsetof(CastSkillRequest, level) == 36);
static_assert(sizeof(CastSkillResult) == 16);
static_assert(offsetof(CastSkillResult, structSize) == 0);
static_assert(offsetof(CastSkillResult, outcome) == 4);
static_assert(offsetof(CastSkillResult, castId) == 8);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::CallbackFault) == 7);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::WrongThread) == 8);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::NotAuthoritative) == 9);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::StaleHandle) == 10);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::Busy) == 11);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::AlreadyExists) == 12);
static_assert(static_cast<uint32_t>(D2RL::Combat::Result::Refused) == 13);
static_assert(static_cast<uint32_t>(D2RL::Combat::SkillCostPhase::Display) == 2);
static_assert(D2RL::Combat::SkillCostClient == 1);
static_assert(D2RL::Combat::SkillCostEventSize == 80);
static_assert(offsetof(D2RL::Combat::SkillCostEvent, reserved) == 68);
static_assert(offsetof(D2RL::Combat::SkillCostEvent, ownerItem) == 72);
static_assert(D2RL::Combat::SkillCostEventOwnerItemFieldEnd == 80);

using D2RL::Combat::ActiveSkillEvent;
using D2RL::Combat::ActiveSkillListener;
using D2RL::Combat::SkillCooldownEvent;
using D2RL::Combat::SkillCooldownListener;
static_assert(sizeof(SkillCooldownEvent) == 32);
static_assert(offsetof(SkillCooldownEvent, structSize) == 0);
static_assert(offsetof(SkillCooldownEvent, flags) == 4);
static_assert(offsetof(SkillCooldownEvent, unit) == 8);
static_assert(offsetof(SkillCooldownEvent, skillId) == 16);
static_assert(offsetof(SkillCooldownEvent, level) == 20);
static_assert(offsetof(SkillCooldownEvent, frames) == 24);
static_assert(offsetof(SkillCooldownEvent, reserved) == 28);
static_assert(sizeof(SkillCooldownListener) == 32);
static_assert(offsetof(SkillCooldownListener, structSize) == 0);
static_assert(offsetof(SkillCooldownListener, flags) == 4);
static_assert(offsetof(SkillCooldownListener, priority) == 8);
static_assert(offsetof(SkillCooldownListener, reserved) == 12);
static_assert(offsetof(SkillCooldownListener, callback) == 16);
static_assert(offsetof(SkillCooldownListener, userData) == 24);
static_assert(sizeof(ActiveSkillEvent) == 56);
static_assert(offsetof(ActiveSkillEvent, structSize) == 0);
static_assert(offsetof(ActiveSkillEvent, flags) == 4);
static_assert(offsetof(ActiveSkillEvent, unit) == 8);
static_assert(offsetof(ActiveSkillEvent, hand) == 16);
static_assert(offsetof(ActiveSkillEvent, reason) == 20);
static_assert(offsetof(ActiveSkillEvent, before) == 24);
static_assert(offsetof(ActiveSkillEvent, after) == 40);
static_assert(sizeof(ActiveSkillListener) == 32);
static_assert(offsetof(ActiveSkillListener, structSize) == 0);
static_assert(offsetof(ActiveSkillListener, flags) == 4);
static_assert(offsetof(ActiveSkillListener, priority) == 8);
static_assert(offsetof(ActiveSkillListener, reserved) == 12);
static_assert(offsetof(ActiveSkillListener, callback) == 16);
static_assert(offsetof(ActiveSkillListener, userData) == 24);
static_assert(static_cast<uint32_t>(D2RL::Combat::StateAction::ReplaceExisting) == 3);
static_assert(static_cast<uint32_t>(D2RL::Combat::StateAction::AddSeparate) == 4);
static_assert(D2RL::Combat::ListenerSelectCurse == 4);
static_assert(D2RL::Combat::ListenerIncludeCold == 8);
static_assert(D2RL::Combat::ListenerSelectLifeTickCredit == 16);
static_assert(D2RL::Combat::ListenerResistanceFloor == 32);
static_assert(static_cast<uint32_t>(D2RL::Combat::Origin::Poison) == 6);
static_assert(static_cast<uint32_t>(D2RL::Combat::Origin::Plugin) == 7);
static_assert(static_cast<uint32_t>(D2RL::Combat::Origin::Chill) == 8);
static_assert(static_cast<uint32_t>(D2RL::Combat::Origin::Freeze) == 9);
static_assert(D2RL::Combat::TimedStateEventRootOwnerFieldEnd == 144);
static_assert(offsetof(D2RL::Combat::TimedStateEvent, sameKindCount) == 144);
static_assert(offsetof(D2RL::Combat::TimedStateEvent, replaceList) == 152);
static_assert(D2RL::Combat::TimedStateEventReplaceListFieldEnd == 160);
static_assert(offsetof(D2RL::Combat::TimedStateEvent, isCurse) == 160);
static_assert(offsetof(D2RL::Combat::TimedStateEvent, reserved3) == 164);
static_assert(offsetof(D2RL::Combat::TimedStateEvent, replaceCurseList) == 168);
static_assert(D2RL::Combat::TimedStateEventReplaceCurseListFieldEnd == 176);
static_assert(offsetof(D2RL::Combat::TimedStateEvent, hitId) == 176);
static_assert(D2RL::Combat::TimedStateEventHitIdFieldEnd == 184);
static_assert(D2RL::Combat::TimedStateEventSize == 184);
static_assert(offsetof(D2RL::Combat::DamageEvent, damage) == 76);
static_assert(offsetof(D2RL::Combat::DamageEvent, hitId) == 80);
static_assert(D2RL::Combat::DamageEventHitIdFieldEnd == 88);
static_assert(D2RL::Combat::DamageEventSize == 88);
static_assert(D2RL::Combat::HitRollEventSize == 80);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, nativeBurn) == 112);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, nativeBurnFrames) == 116);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, nativePoisonFrames) == 120);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, burn) == 124);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, burnFrames) == 128);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, poisonFrames) == 132);
static_assert(offsetof(D2RL::Combat::DamageBuildEvent, instantPoison) == 136);
static_assert(D2RL::Combat::DamageBuildEventAilmentsFieldEnd == 140);
static_assert(D2RL::Combat::DamageBuildEventSize == 144);
static_assert(offsetof(D2RL::Combat::MitigationEvent, beforeFloor) == 88);
static_assert(D2RL::Combat::MitigationEventMinimumResistanceFieldEnd == 96);
static_assert(D2RL::Combat::MitigationEventSize == 96);
static_assert(D2RL::Combat::HitEventSize == 104);
static_assert(D2RL::Combat::HitResultEventSize == 80);
static_assert(offsetof(D2RL::Combat::LifeTickEvent, selectedCredit) == 48);
static_assert(D2RL::Combat::LifeTickEventSelectedCreditFieldEnd == 56);
static_assert(D2RL::Combat::LifeTickEventSize == 56);
static_assert(D2RL::Combat::UnitDeathEventSize == 40);
static_assert(D2RL::Combat::UnitKilledEventSize == 40);
static_assert(D2RL::Combat::TimedStateEndEventSize == 48);
static_assert(D2RL::Combat::TimedStateRequestSize == 304);
static_assert(D2RL::Combat::TimedStateEndListenerSize == 32);
static_assert(D2RL::Combat::AuraTickEventSize == 48);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, structSize) == 0);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, action) == 4);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, unit) == 8);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, skillId) == 16);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, level) == 20);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, source) == 24);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, reserved) == 28);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, aura) == 32);
static_assert(offsetof(D2RL::Combat::AuraTickEvent, castId) == 40);
static_assert(D2RL::Combat::AuraTickListenerSize == 32);
static_assert(offsetof(D2RL::Combat::AuraTickListener, structSize) == 0);
static_assert(offsetof(D2RL::Combat::AuraTickListener, flags) == 4);
static_assert(offsetof(D2RL::Combat::AuraTickListener, priority) == 8);
static_assert(offsetof(D2RL::Combat::AuraTickListener, reserved) == 12);
static_assert(offsetof(D2RL::Combat::AuraTickListener, callback) == 16);
static_assert(offsetof(D2RL::Combat::AuraTickListener, userData) == 24);
static_assert(D2RL::Combat::AuraStartRequestSize == 24);
static_assert(offsetof(D2RL::Combat::AuraStartRequest, structSize) == 0);
static_assert(offsetof(D2RL::Combat::AuraStartRequest, flags) == 4);
static_assert(offsetof(D2RL::Combat::AuraStartRequest, unit) == 8);
static_assert(offsetof(D2RL::Combat::AuraStartRequest, skillId) == 16);
static_assert(offsetof(D2RL::Combat::AuraStartRequest, level) == 20);
static_assert(sizeof(D2RL::Stats::StatEntry) == 16);
static_assert(static_cast<uint32_t>(D2RL::Stats::Result::CallbackFault) == 7);
static_assert(static_cast<uint32_t>(D2RL::Stats::Result::WrongThread) == 8);
static_assert(static_cast<uint32_t>(D2RL::Stats::Result::NotAuthoritative) == 9);
static_assert(static_cast<uint32_t>(D2RL::Stats::Result::StaleHandle) == 10);
static_assert(D2RL::Stats::AllStatLists == 0xFFFFFFFFU && D2RL::Stats::NoState == 0xFFFFFFFFU);

static_assert(offsetof(D2RL::WidgetService, getGlyphText) == 344 && D2RL::WidgetServiceGetGlyphTextFieldEnd == 352);
static_assert(offsetof(D2RL::WidgetService, setActionPrompt) == 352 && D2RL::WidgetServiceSetActionPromptFieldEnd == 360);
static_assert(offsetof(D2RL::WidgetService, getAttributeBallState) == 360 && D2RL::WidgetServiceGetAttributeBallStateFieldEnd == 368);
static_assert(offsetof(D2RL::WidgetService, setImageColor) == 368 && D2RL::WidgetServiceSetImageColorFieldEnd == 376);
static_assert(offsetof(D2RL::WidgetService, resetImageColor) == 376 && D2RL::WidgetServiceResetImageColorFieldEnd == 384);
static_assert(sizeof(D2RL::WidgetService) == 384);
static_assert(D2RL::Widgets::AttributeBallStateSize == 28 && D2RL::Widgets::AttributeBallStateRequiredSize == 28);
static_assert(D2RL::Widgets::ImageColorSize == 28 && D2RL::Widgets::ImageColorRequiredSize == 28);
static_assert(D2RL::Widgets::ActionPromptDescriptorSize == 24);
static_assert(static_cast<uint32_t>(D2RL::Widgets::ActionPromptFlag::None) == 0 && static_cast<uint32_t>(D2RL::Widgets::ActionPromptFlag::Show) == 1);
static_assert(offsetof(D2RL::Widgets::FocusEntry, place) == 288);
static_assert(D2RL::Widgets::FocusEntryRequiredSize == 336);
static_assert(offsetof(D2RL::Widgets::UiFocus, focused) == 8 && offsetof(D2RL::Widgets::UiFocus, hovered) == 344);
static_assert(D2RL::Widgets::UiFocusRequiredSize == 680);
static_assert(D2RL::Widgets::UiFocusEventRequiredSize == 16);
static_assert(D2RL::Widgets::UiFocusListenerRequiredSize == 32);
static_assert(D2RL::Widgets::WidgetInfoRequiredSize == 216);
static_assert(D2RL::Widgets::LayoutRectRequiredSize == 32);
static_assert(D2RL::Widgets::PointRequiredSize == 8);
static_assert(alignof(D2RL::WidgetService) == 8);
static_assert(static_cast<uint32_t>(D2RL::WidgetService::Id) == 12);
static_assert(D2RL::WidgetService::AbiVersion == 1);
static_assert(offsetof(D2RL::WidgetService, serviceSize) == 0);
static_assert(offsetof(D2RL::WidgetService, serviceVersion) == 4);
static_assert(offsetof(D2RL::WidgetService, findPanel) == 8);
static_assert(offsetof(D2RL::WidgetService, findWidget) == 16);
static_assert(offsetof(D2RL::WidgetService, getWidgetRect) == 24);
static_assert(offsetof(D2RL::WidgetService, setWidgetVisible) == 32);
static_assert(offsetof(D2RL::WidgetService, setWidgetEnabled) == 40);
static_assert(offsetof(D2RL::WidgetService, dispatchUiAction) == 48);
static_assert(offsetof(D2RL::WidgetService, getInputText) == 56);
static_assert(offsetof(D2RL::WidgetService, setText) == 64);
static_assert(offsetof(D2RL::WidgetService, setTooltipText) == 72);
static_assert(offsetof(D2RL::WidgetService, setImageSprite) == 80);
static_assert(offsetof(D2RL::WidgetService, getDropdownSelection) == 88);
static_assert(offsetof(D2RL::WidgetService, setDropdownUpdateMessage) == 96);
static_assert(offsetof(D2RL::WidgetService, getWidgetState) == 104);
static_assert(offsetof(D2RL::WidgetService, getText) == 112);
static_assert(offsetof(D2RL::WidgetService, setInputText) == 120);
static_assert(offsetof(D2RL::WidgetService, clearInputText) == 128);
static_assert(offsetof(D2RL::WidgetService, focusWidget) == 136);
static_assert(offsetof(D2RL::WidgetService, setWidgetRect) == 144);
static_assert(offsetof(D2RL::WidgetService, setDropdownSelection) == 152);
static_assert(offsetof(D2RL::WidgetService, getToggleState) == 160);
static_assert(offsetof(D2RL::WidgetService, setToggleState) == 168);
static_assert(offsetof(D2RL::WidgetService, getSliderValue) == 176);
static_assert(offsetof(D2RL::WidgetService, setSliderValue) == 184);
static_assert(offsetof(D2RL::WidgetService, setWidgetEventMessage) == 192);
static_assert(offsetof(D2RL::WidgetService, getWidgetScreenRect) == 200);
static_assert(offsetof(D2RL::WidgetService, releaseHandle) == 208);
static_assert(offsetof(D2RL::WidgetService, getUiFocus) == 216);
static_assert(offsetof(D2RL::WidgetService, registerUiFocusListener) == 224);
static_assert(offsetof(D2RL::WidgetService, unregisterUiFocusListener) == 232);
static_assert(offsetof(D2RL::WidgetService, getWidgetInfo) == 240);
static_assert(offsetof(D2RL::WidgetService, forEachChildWidget) == 248);
static_assert(offsetof(D2RL::WidgetService, getWidgetLayoutRect) == 256);
static_assert(offsetof(D2RL::WidgetService, uiToOverlayPoint) == 264);
static_assert(offsetof(D2RL::WidgetService, overlayToUiPoint) == 272);
static_assert(offsetof(D2RL::WidgetService, setButtonFrame) == 280);
static_assert(offsetof(D2RL::WidgetService, getTabSelection) == 288);
static_assert(offsetof(D2RL::WidgetService, setTabSelection) == 296);
static_assert(offsetof(D2RL::WidgetService, addChildLayout) == 304);
static_assert(offsetof(D2RL::WidgetService, removeChildLayout) == 312);
static_assert(offsetof(D2RL::WidgetService, getSliderRange) == 320);
static_assert(offsetof(D2RL::WidgetService, getDropdownItemCount) == 328);
static_assert(offsetof(D2RL::WidgetService, clearFocus) == 336);
static_assert(D2RL::WidgetServiceRequiredSize == 64);
static_assert(D2RL::WidgetServiceSetTextFieldEnd == 72);
static_assert(D2RL::WidgetServiceSetTooltipTextFieldEnd == 80);
static_assert(D2RL::WidgetServiceSetImageSpriteFieldEnd == 88);
static_assert(D2RL::WidgetServiceDropdownSelectionFieldEnd == 96);
static_assert(D2RL::WidgetServiceSetDropdownUpdateMessageFieldEnd == 104);
static_assert(D2RL::WidgetServiceSetWidgetEventMessageFieldEnd == 200);
static_assert(D2RL::WidgetServiceGetWidgetScreenRectFieldEnd == 208);
static_assert(D2RL::WidgetServiceReleaseHandleFieldEnd == 216);

// Graphics service ABI, including Direct3D pointer types and callback signatures.
namespace Graphics = D2RL::Graphics;
using D2RL::GraphicsService;

static_assert(static_cast<uint32_t>(D2RL::ServiceId::Graphics) == 31);
static_assert(GraphicsService::Id == D2RL::ServiceId::Graphics);
static_assert(GraphicsService::AbiVersion == 1);
static_assert(sizeof(GraphicsService) == 40 && alignof(GraphicsService) == 8);
static_assert(D2RL::GraphicsServiceSize == 40 && D2RL::GraphicsServiceRequiredSize == 40);
static_assert(static_cast<uint32_t>(D2RL::Graphics::DeviceEventFlags::GpuIdle) == 1);
static_assert(offsetof(GraphicsService, serviceSize) == 0);
static_assert(offsetof(GraphicsService, serviceVersion) == 4);
static_assert(offsetof(GraphicsService, getDeviceInfo) == 8 && D2RL::GraphicsServiceGetDeviceInfoFieldEnd == 16);
static_assert(offsetof(GraphicsService, registerDeviceListener) == 16 && D2RL::GraphicsServiceRegisterDeviceListenerFieldEnd == 24);
static_assert(offsetof(GraphicsService, registerRenderListener) == 24 && D2RL::GraphicsServiceRegisterRenderListenerFieldEnd == 32);
static_assert(offsetof(GraphicsService, unregisterListener) == 32 && D2RL::GraphicsServiceUnregisterListenerFieldEnd == 40);
static_assert(std::is_same_v<decltype(GraphicsService::getDeviceInfo), Graphics::Result(__cdecl*)(const D2RL::PluginContext*, Graphics::DeviceInfo*) noexcept>);
static_assert(std::is_same_v<decltype(GraphicsService::registerDeviceListener),
	Graphics::Result(__cdecl*)(const D2RL::PluginContext*, const Graphics::DeviceListenerRegistration*, Graphics::ListenerHandle*) noexcept>);
static_assert(std::is_same_v<decltype(GraphicsService::registerRenderListener),
	Graphics::Result(__cdecl*)(const D2RL::PluginContext*, const Graphics::RenderListenerRegistration*, Graphics::ListenerHandle*) noexcept>);
static_assert(std::is_same_v<decltype(GraphicsService::unregisterListener), Graphics::Result(__cdecl*)(const D2RL::PluginContext*, Graphics::ListenerHandle) noexcept>);

static_assert(std::is_same_v<Graphics::ListenerHandle, uint64_t> && Graphics::InvalidListenerHandle == 0);
static_assert(std::is_same_v<std::underlying_type_t<Graphics::Result>, uint32_t>);
static_assert(static_cast<uint32_t>(Graphics::Result::Success) == 0);
static_assert(static_cast<uint32_t>(Graphics::Result::InvalidArgument) == 1);
static_assert(static_cast<uint32_t>(Graphics::Result::Unsupported) == 2);
static_assert(static_cast<uint32_t>(Graphics::Result::NotReady) == 3);
static_assert(static_cast<uint32_t>(Graphics::Result::OwnerInactive) == 4);
static_assert(static_cast<uint32_t>(Graphics::Result::OwnerMismatch) == 5);
static_assert(static_cast<uint32_t>(Graphics::Result::NotFound) == 6);
static_assert(static_cast<uint32_t>(Graphics::Result::WrongThread) == 7);
static_assert(static_cast<uint32_t>(Graphics::Result::NotAuthoritative) == 8);
static_assert(static_cast<uint32_t>(Graphics::Result::CallbackFault) == 9);
static_assert(static_cast<uint32_t>(Graphics::Result::Unavailable) == 10);
static_assert(std::is_same_v<std::underlying_type_t<Graphics::DeviceChange>, uint32_t>);
static_assert(static_cast<uint32_t>(Graphics::DeviceChange::DeviceReady) == 0);
static_assert(static_cast<uint32_t>(Graphics::DeviceChange::BeforeResize) == 1);
static_assert(static_cast<uint32_t>(Graphics::DeviceChange::AfterResize) == 2);
static_assert(static_cast<uint32_t>(Graphics::DeviceChange::DeviceClosing) == 3);
static_assert(std::is_same_v<std::underlying_type_t<Graphics::RenderFrameFlags>, uint32_t>);
static_assert(static_cast<uint32_t>(Graphics::RenderFrameFlags::BackBuffer) == 1);

static_assert(Graphics::DeviceInfoSize == 48 && alignof(Graphics::DeviceInfo) == 8);
static_assert(Graphics::DeviceInfoRequiredSize == 48);
static_assert(offsetof(Graphics::DeviceInfo, structSize) == 0);
static_assert(offsetof(Graphics::DeviceInfo, flags) == 4);
static_assert(offsetof(Graphics::DeviceInfo, device) == 8);
static_assert(offsetof(Graphics::DeviceInfo, queue) == 16);
static_assert(offsetof(Graphics::DeviceInfo, format) == 24);
static_assert(offsetof(Graphics::DeviceInfo, colorSpace) == 28);
static_assert(offsetof(Graphics::DeviceInfo, backBufferCount) == 32);
static_assert(offsetof(Graphics::DeviceInfo, width) == 36);
static_assert(offsetof(Graphics::DeviceInfo, height) == 40);
static_assert(offsetof(Graphics::DeviceInfo, reserved) == 44);
static_assert(std::is_same_v<decltype(Graphics::DeviceInfo::device), ID3D12Device*>);
static_assert(std::is_same_v<decltype(Graphics::DeviceInfo::queue), ID3D12CommandQueue*>);

static_assert(Graphics::DeviceEventSize == 72 && alignof(Graphics::DeviceEvent) == 8);
static_assert(offsetof(Graphics::DeviceEvent, structSize) == 0);
static_assert(offsetof(Graphics::DeviceEvent, flags) == 4);
static_assert(offsetof(Graphics::DeviceEvent, listener) == 8);
static_assert(offsetof(Graphics::DeviceEvent, change) == 16);
static_assert(offsetof(Graphics::DeviceEvent, reserved) == 20);
static_assert(offsetof(Graphics::DeviceEvent, info) == 24);
static_assert(std::is_same_v<decltype(Graphics::DeviceEvent::listener), Graphics::ListenerHandle>);
static_assert(std::is_same_v<decltype(Graphics::DeviceEvent::change), Graphics::DeviceChange>);
static_assert(std::is_same_v<decltype(Graphics::DeviceEvent::info), Graphics::DeviceInfo>);

static_assert(Graphics::RenderFrameSize == 64 && alignof(Graphics::RenderFrame) == 8);
static_assert(offsetof(Graphics::RenderFrame, structSize) == 0);
static_assert(offsetof(Graphics::RenderFrame, flags) == 4);
static_assert(offsetof(Graphics::RenderFrame, commandList) == 8);
static_assert(offsetof(Graphics::RenderFrame, target) == 16);
static_assert(offsetof(Graphics::RenderFrame, targetView) == 24);
static_assert(offsetof(Graphics::RenderFrame, format) == 32);
static_assert(offsetof(Graphics::RenderFrame, width) == 36);
static_assert(offsetof(Graphics::RenderFrame, height) == 40);
static_assert(offsetof(Graphics::RenderFrame, backBufferIndex) == 44);
static_assert(offsetof(Graphics::RenderFrame, frameNumber) == 48);
static_assert(offsetof(Graphics::RenderFrame, phase) == 56);
static_assert(offsetof(Graphics::RenderFrame, reserved) == 60);
static_assert(std::is_same_v<decltype(Graphics::RenderFrame::commandList), ID3D12GraphicsCommandList*>);
static_assert(std::is_same_v<decltype(Graphics::RenderFrame::target), ID3D12Resource*>);
static_assert(std::is_same_v<decltype(Graphics::RenderFrame::targetView), uintptr_t>);
static_assert(std::is_same_v<decltype(Graphics::RenderFrame::phase), D2RL::Overlay::Phase>);

static_assert(Graphics::DeviceListenerRegistrationSize == 32 && alignof(Graphics::DeviceListenerRegistration) == 8);
static_assert(Graphics::DeviceListenerRegistrationRequiredSize == 32);
static_assert(offsetof(Graphics::DeviceListenerRegistration, structSize) == 0);
static_assert(offsetof(Graphics::DeviceListenerRegistration, flags) == 4);
static_assert(offsetof(Graphics::DeviceListenerRegistration, priority) == 8);
static_assert(offsetof(Graphics::DeviceListenerRegistration, reserved) == 12);
static_assert(offsetof(Graphics::DeviceListenerRegistration, callback) == 16);
static_assert(offsetof(Graphics::DeviceListenerRegistration, userData) == 24);
static_assert(std::is_same_v<decltype(Graphics::DeviceListenerRegistration::priority), int32_t>);
static_assert(std::is_same_v<decltype(Graphics::DeviceListenerRegistration::callback), void(__cdecl*)(const D2RL::PluginContext*, const Graphics::DeviceEvent*, void*) noexcept>);

static_assert(Graphics::RenderListenerRegistrationSize == 40 && alignof(Graphics::RenderListenerRegistration) == 8);
static_assert(Graphics::RenderListenerRegistrationRequiredSize == 40);
static_assert(offsetof(Graphics::RenderListenerRegistration, structSize) == 0);
static_assert(offsetof(Graphics::RenderListenerRegistration, flags) == 4);
static_assert(offsetof(Graphics::RenderListenerRegistration, priority) == 8);
static_assert(offsetof(Graphics::RenderListenerRegistration, reserved) == 12);
static_assert(offsetof(Graphics::RenderListenerRegistration, phase) == 16);
static_assert(offsetof(Graphics::RenderListenerRegistration, reserved2) == 20);
static_assert(offsetof(Graphics::RenderListenerRegistration, callback) == 24);
static_assert(offsetof(Graphics::RenderListenerRegistration, userData) == 32);
static_assert(std::is_same_v<decltype(Graphics::RenderListenerRegistration::priority), int32_t>);
static_assert(std::is_same_v<decltype(Graphics::RenderListenerRegistration::phase), D2RL::Overlay::Phase>);
static_assert(std::is_same_v<decltype(Graphics::RenderListenerRegistration::callback), void(__cdecl*)(const D2RL::PluginContext*, const Graphics::RenderFrame*, void*) noexcept>);

// Public reimplemented game functions. Plugins import them by ordinal, so these numbers never change.
namespace Reimpl = D2RL::Reimplementations;
static_assert(Reimpl::GetActFromLevelIdInfo.ordinal == 2'008);
static_assert(Reimpl::PlaceOutdoorPresetGroupInfo.ordinal == 2'009);
static_assert(Reimpl::GetNamespacedStringIdOrDefaultInfo.ordinal == 2'010);
static_assert(Reimpl::GetNamespacedStringByIdInfo.ordinal == 2'011);
static_assert(std::string_view(Reimpl::GetActFromLevelIdInfo.name) == "GetActFromLevelId");
static_assert(std::string_view(Reimpl::PlaceOutdoorPresetGroupInfo.name) == "PlaceOutdoorPresetGroup");
static_assert(std::string_view(Reimpl::GetNamespacedStringIdOrDefaultInfo.name) == "GetNamespacedStringIdOrDefault");
static_assert(std::string_view(Reimpl::GetNamespacedStringByIdInfo.name) == "GetNamespacedStringById");
static_assert(Reimpl::GetActFromLevelIdInfo.stability == Reimpl::Stability::Supported);
static_assert(Reimpl::PlaceOutdoorPresetGroupInfo.stability == Reimpl::Stability::TargetSpecific);
static_assert(Reimpl::GetNamespacedStringIdOrDefaultInfo.stability == Reimpl::Stability::Supported);
static_assert(Reimpl::GetNamespacedStringByIdInfo.stability == Reimpl::Stability::Supported);
static_assert(std::is_same_v<Reimpl::PlaceOutdoorPresetGroupFn, uint32_t(__fastcall*)(uint8_t, D2RL::Native::DrlgLevel*, int32_t, int32_t, int32_t, int32_t) noexcept>);
static_assert(sizeof(Reimpl::StringView) == 16);
static_assert(alignof(Reimpl::StringView) == 8);
static_assert(offsetof(Reimpl::StringView, data) == 0);
static_assert(offsetof(Reimpl::StringView, size) == 8);

static int failures = 0;

static void Check(bool condition, const char* message) {
	if (!condition) {
		std::fprintf(stderr, "%s\n", message);
		++failures;
	}
}

struct QueryState {
	const D2RL::PluginContext* context         = nullptr;
	const void*                table           = nullptr;
	D2RL::ServiceQueryResult   result          = D2RL::ServiceQueryResult::Success;
	uint32_t                   expectedId      = 0;
	uint32_t                   expectedVersion = 1;
	uint32_t                   calls           = 0;
};

static QueryState state;

static auto __cdecl Query(const D2RL::PluginContext* context, D2RL::ServiceId id, uint32_t version, const void** output) noexcept -> D2RL::ServiceQueryResult {
	Check(context == state.context, "Query forwards the plugin context");
	const auto idValue = static_cast<uint32_t>(id);
	Check(idValue == state.expectedId, "Query requests the service's assigned ID");
	Check(version == state.expectedVersion, "Query requests the service's ABI version");
	Check(*output == nullptr, "Query starts with an empty output");
	++state.calls;
	*output = state.table;
	return state.result;
}

template <typename Service>
static void TestService(uint32_t expectedId) {
	Service             table { .serviceSize = sizeof(Service), .serviceVersion = Service::AbiVersion };
	D2RL::PluginApi     api { .apiSize = D2RL::PluginApiSize, .queryService = Query };
	D2RL::PluginContext context { .contextSize = D2RL::PluginContextSize, .abiVersion = D2RL_PLUGIN_ABI_VERSION, .api = &api };
	state = { .context = &context, .table = &table, .expectedId = expectedId, .expectedVersion = Service::AbiVersion };

	const Service* service = nullptr;
	auto           result  = context.QueryService(&service);
	Check(result == D2RL::ServiceQueryResult::Success && service == &table, "Member query returns the service table");
	Check(state.calls == 1, "Member query calls the loader once");

	service = nullptr;
	result  = D2RL::QueryService(&context, &service);
	Check(result == D2RL::ServiceQueryResult::Success && service == &table, "Free query returns the service table");
	Check(state.calls == 2, "Free query calls the loader once");

	constexpr std::array errors {
		D2RL::ServiceQueryResult::InvalidArgument,
		D2RL::ServiceQueryResult::UnknownService,
		D2RL::ServiceQueryResult::UnsupportedVersion,
		D2RL::ServiceQueryResult::Unavailable,
		D2RL::ServiceQueryResult::OwnerInactive,
	};
	for (auto error : errors) {
		state.result = error;
		service      = &table;
		result       = context.QueryService(&service);
		Check(result == error && service == nullptr, "Member query preserves errors and clears output");

		service = &table;
		result  = D2RL::QueryService(&context, &service);
		Check(result == error && service == nullptr, "Free query preserves errors and clears output");
	}

	const auto      calls    = state.calls;
	const Service** noOutput = nullptr;
	result                   = context.QueryService(noOutput);
	Check(result == D2RL::ServiceQueryResult::InvalidArgument, "Member query rejects a null output");
	result = D2RL::QueryService(&context, noOutput);
	Check(result == D2RL::ServiceQueryResult::InvalidArgument, "Free query rejects a null output");
	Check(state.calls == calls, "Invalid outputs do not call the loader");

	service = &table;
	result  = D2RL::QueryService(nullptr, &service);
	Check(result == D2RL::ServiceQueryResult::InvalidArgument && service == nullptr, "Null context clears output");
	result = D2RL::QueryService(nullptr, noOutput);
	Check(result == D2RL::ServiceQueryResult::InvalidArgument, "Null context and output are rejected");

	api.queryService = nullptr;
	service          = &table;
	result           = context.QueryService(&service);
	Check(result == D2RL::ServiceQueryResult::Unavailable && service == nullptr, "Missing query callback reports unavailable");

	api.queryService = Query;
	api.apiSize      = D2RL::PluginApiV2Size;
	service          = &table;
	result           = context.QueryService(&service);
	Check(result == D2RL::ServiceQueryResult::Unavailable && service == nullptr, "Older API without service queries reports unavailable");

	api.apiSize = D2RL::PluginApiSize;
	context.api = nullptr;
	service     = &table;
	result      = context.QueryService(&service);
	Check(result == D2RL::ServiceQueryResult::Unavailable && service == nullptr, "Missing API reports unavailable");

	context.api         = &api;
	context.contextSize = 0;
	service             = &table;
	result              = context.QueryService(&service);
	Check(result == D2RL::ServiceQueryResult::Unavailable && service == nullptr, "Incomplete context reports unavailable");
	Check(state.calls == calls, "Unavailable APIs do not call the loader");
}

static void TestRawQuery() {
	D2RL::InventoryService table {};
	D2RL::PluginApi        api { .apiSize = D2RL::PluginApiSize, .queryService = Query };
	D2RL::PluginContext    context { .contextSize = D2RL::PluginContextSize, .abiVersion = D2RL_PLUGIN_ABI_VERSION, .api = &api };
	state               = { .context = &context, .table = &table, .expectedId = 5 };
	const void* service = nullptr;
	const auto  id      = static_cast<D2RL::ServiceId>(5);
	auto        result  = context.QueryService(id, 1, &service);
	Check(result == D2RL::ServiceQueryResult::Success && service == &table, "Raw query accepts numeric ID and version");
	service = nullptr;
	result  = D2RL::QueryService(&context, id, 1, &service);
	Check(result == D2RL::ServiceQueryResult::Success && service == &table, "Raw free query accepts numeric ID and version");
}

struct FakeDiagnostics {
	bool                                                 stockBytes = false;
	D2RL::ServiceQueryResult                             query      = D2RL::ServiceQueryResult::Success;
	std::array<D2RL::Diagnostics::ModificationRange, 17> ranges {};
	uint32_t                                             rangeCount = 0;
};

static FakeDiagnostics fakeDiagnostics;

static auto __cdecl FakeCheckExpectedBytes(const D2RL::PluginContext*, uint64_t, const void*, uint32_t) noexcept -> bool {
	return fakeDiagnostics.stockBytes;
}

static auto __cdecl FakeEnumerateRanges(const D2RL::PluginContext*, const D2RL::Diagnostics::HookQuery*, D2RL::Diagnostics::ModificationRange* ranges, uint32_t capacity, uint32_t* count) noexcept
	-> D2RL::Diagnostics::Result {
	*count = fakeDiagnostics.rangeCount;
	if (capacity < fakeDiagnostics.rangeCount) {
		return D2RL::Diagnostics::Result::BufferTooSmall;
	}
	std::copy_n(fakeDiagnostics.ranges.begin(), fakeDiagnostics.rangeCount, ranges);
	return D2RL::Diagnostics::Result::Success;
}

static const D2RL::DiagnosticsService fakeDiagnosticsService {
	.serviceSize                 = D2RL::DiagnosticsServiceSize,
	.serviceVersion              = D2RL::DiagnosticsService::AbiVersion,
	.enumerateModificationRanges = FakeEnumerateRanges,
};

static auto __cdecl QueryFakeDiagnostics(const D2RL::PluginContext*, D2RL::ServiceId, uint32_t, const void** output) noexcept -> D2RL::ServiceQueryResult {
	if (fakeDiagnostics.query == D2RL::ServiceQueryResult::Success) {
		*output = &fakeDiagnosticsService;
	}
	return fakeDiagnostics.query;
}

static auto MakeRange(D2RL::Diagnostics::ModificationState state, D2RL::Diagnostics::ModificationKind kind, D2RL::Diagnostics::CallThroughState callThrough) -> D2RL::Diagnostics::ModificationRange {
	return { .structSize = D2RL::Diagnostics::ModificationRangeSize, .rva = 0x1000, .size = 5, .state = state, .kind = kind, .callThrough = callThrough };
}

static void TestCallThroughCheck() {
	using D2RL::Diagnostics::CallThroughState;
	using D2RL::Diagnostics::ModificationKind;
	using D2RL::Diagnostics::ModificationState;
	const auto hook      = MakeRange(ModificationState::Tracked, ModificationKind::InlineHook, CallThroughState::Yes);
	const auto untracked = MakeRange(ModificationState::Untracked, ModificationKind::Unknown, CallThroughState::Unknown);
	const auto patch     = MakeRange(ModificationState::Tracked, ModificationKind::BytePatch, CallThroughState::Unknown);
	const auto noCall    = MakeRange(ModificationState::Tracked, ModificationKind::InlineHook, CallThroughState::No);

	struct Case {
		const char*                          name;
		bool                                 stockBytes;
		D2RL::ServiceQueryResult             query;
		D2RL::Diagnostics::ModificationRange last;
		uint32_t                             rangeCount;
		bool                                 expected;
	};

	constexpr auto   Available = D2RL::ServiceQueryResult::Success;
	constexpr auto   Missing   = D2RL::ServiceQueryResult::Unavailable;
	const std::array cases {
		Case { "Stock bytes pass the call-through check",                    true,  Missing,   hook,      0,  true  },
		Case { "Only call-through hooks pass the call-through check",        false, Available, hook,      2,  true  },
		Case { "An untracked range fails the call-through check",            false, Available, untracked, 2,  false },
		Case { "A byte patch fails the call-through check",                  false, Available, patch,     2,  false },
		Case { "A hook without call-through fails the call-through check",   false, Available, noCall,    2,  false },
		Case { "More than 16 ranges fail the call-through check",            false, Available, hook,      17, false },
		Case { "Changed bytes without ranges fail the call-through check",   false, Available, hook,      0,  false },
		Case { "A missing diagnostics service fails the call-through check", false, Missing,   hook,      2,  false },
	};

	D2RL::PluginApi     api { .apiSize = D2RL::PluginApiSize, .checkExpectedBytes = FakeCheckExpectedBytes, .queryService = QueryFakeDiagnostics };
	D2RL::PluginContext context { .contextSize = D2RL::PluginContextSize, .abiVersion = D2RL_PLUGIN_ABI_VERSION, .api = &api };
	const uint8_t       expected[] { 0x48, 0x89, 0x5C, 0x24, 0x08 };
	for (const Case& test : cases) {
		fakeDiagnostics = { .stockBytes = test.stockBytes, .query = test.query, .rangeCount = test.rangeCount };
		fakeDiagnostics.ranges.fill(hook);
		if (test.rangeCount != 0) {
			fakeDiagnostics.ranges[test.rangeCount - 1] = test.last;
		}
		Check(D2RL::CheckExpectedBytesOrCallThrough(&context, 0x1000, expected, sizeof(expected)) == test.expected, test.name);
	}
	Check(!D2RL::CheckExpectedBytesOrCallThrough(nullptr, 0x1000, expected, sizeof(expected)), "A null context fails the call-through check");
}

struct SharedPriceTable {
	uint32_t value;
};

static SharedPriceTable priceTable { .value = 42 };
static uint32_t         priceReleases = 0;

static auto __cdecl AcquirePriceService(const D2RL::PluginContext*, const D2RL::PluginCommunication::AcquireServiceRequest* request, D2RL::PluginCommunication::AcquiredService* acquired) noexcept
	-> D2RL::PluginCommunication::Result {
	Check(std::strcmp(request->providerPluginId, "example.prices") == 0, "The lease helper forwards the provider ID");
	Check(std::strcmp(request->name, "price-api") == 0, "The lease helper forwards the service name");
	Check(request->minimumVersion == 1 && request->minimumTableSize == sizeof(SharedPriceTable), "The lease helper forwards version and size requirements");
	*acquired = {
		.structSize     = D2RL::PluginCommunication::AcquiredServiceSize,
		.handle         = 10,
		.table          = &priceTable,
		.serviceVersion = 2,
		.tableSize      = sizeof(priceTable),
	};
	return D2RL::PluginCommunication::Result::Success;
}

static auto __cdecl ReleasePriceService(const D2RL::PluginContext*, D2RL::PluginCommunication::ServiceHandle handle) noexcept -> D2RL::PluginCommunication::Result {
	Check(handle == 10, "The lease helper releases the acquired handle");
	++priceReleases;
	return D2RL::PluginCommunication::Result::Success;
}

static void TestPluginServiceLease() {
	D2RL::PluginContext                    context {};
	const D2RL::PluginCommunicationService communication {
		.serviceSize    = D2RL::PluginCommunicationServiceSize,
		.serviceVersion = D2RL::PluginCommunicationService::AbiVersion,
		.acquireService = AcquirePriceService,
		.releaseService = ReleasePriceService,
	};

	priceReleases = 0;
	{
		D2RL::PluginCommunication::ServiceLease<SharedPriceTable> lease;
		const auto result = D2RL::PluginCommunication::Acquire(&context, &communication, "example.prices", "price-api", 1, sizeof(SharedPriceTable), &lease);
		Check(result == D2RL::PluginCommunication::Result::Success, "The lease helper acquires a compatible plugin service");
		Check(lease && lease->value == 42 && lease.Version() == 2 && lease.Size() == sizeof(priceTable), "The lease exposes the table, version, and size");

		D2RL::PluginCommunication::ServiceLease<SharedPriceTable> moved(std::move(lease));
		Check(!lease && moved, "Moving a lease transfers its handle");
	}
	Check(priceReleases == 1, "Destroying the lease releases its handle once");
}

// The NetworkService table of SDK 0.3.0, before the client command observers. A
// plugin built with that header uses this layout. The new table must start with
// the same fields at the same offsets, so such a plugin still works.
struct NetworkServiceV1 {
	uint32_t                           serviceSize;
	uint32_t                           serviceVersion;
	D2RL::Network::RegisterChannelFn   registerChannel;
	D2RL::Network::UnregisterChannelFn unregisterChannel;
	D2RL::Network::GetChannelInfoFn    getChannelInfo;
	D2RL::Network::ConnectToHostFn     connectToHost;
	D2RL::Network::SendToHostFn        sendToHost;
	D2RL::Network::SendToClientFn      sendToClient;
	D2RL::Network::GetPeerPlayerFn     getPeerPlayer;
};

static_assert(sizeof(NetworkServiceV1) == 64);
static_assert(offsetof(NetworkServiceV1, registerChannel) == offsetof(D2RL::NetworkService, registerChannel));
static_assert(offsetof(NetworkServiceV1, unregisterChannel) == offsetof(D2RL::NetworkService, unregisterChannel));
static_assert(offsetof(NetworkServiceV1, getChannelInfo) == offsetof(D2RL::NetworkService, getChannelInfo));
static_assert(offsetof(NetworkServiceV1, connectToHost) == offsetof(D2RL::NetworkService, connectToHost));
static_assert(offsetof(NetworkServiceV1, sendToHost) == offsetof(D2RL::NetworkService, sendToHost));
static_assert(offsetof(NetworkServiceV1, sendToClient) == offsetof(D2RL::NetworkService, sendToClient));
static_assert(offsetof(NetworkServiceV1, getPeerPlayer) == offsetof(D2RL::NetworkService, getPeerPlayer));

// The table with the client command observers and without the wrappers. A plugin
// built with that header (the first draft of SDK 0.4.0) uses this layout.
struct NetworkServiceV2 {
	NetworkServiceV1                         base;
	D2RL::Network::ObserveClientCommandsFn   observeClientCommands;
	D2RL::Network::UnobserveClientCommandsFn unobserveClientCommands;
};

static_assert(sizeof(NetworkServiceV2) == 80);
static_assert(offsetof(NetworkServiceV2, observeClientCommands) == offsetof(D2RL::NetworkService, observeClientCommands));
static_assert(offsetof(NetworkServiceV2, unobserveClientCommands) == offsetof(D2RL::NetworkService, unobserveClientCommands));

// The table with the client command observers and wrappers and without the server
// command observers (96 bytes). A plugin built with that header (the SDK before the
// server command observers) uses this layout.
struct NetworkServiceV3 {
	NetworkServiceV2                     base;
	D2RL::Network::WrapClientCommandFn   wrapClientCommand;
	D2RL::Network::UnwrapClientCommandFn unwrapClientCommand;
};

static_assert(sizeof(NetworkServiceV3) == 96);
static_assert(offsetof(NetworkServiceV3, wrapClientCommand) == offsetof(D2RL::NetworkService, wrapClientCommand));
static_assert(offsetof(NetworkServiceV3, unwrapClientCommand) == offsetof(D2RL::NetworkService, unwrapClientCommand));

// The table with the server command observers and without the server command wrappers
// (112 bytes). A plugin built with that header (the SDK before the server command
// wrappers) uses this layout.
struct NetworkServiceV4 {
	NetworkServiceV3                         base;
	D2RL::Network::ObserveServerCommandsFn   observeServerCommands;
	D2RL::Network::UnobserveServerCommandsFn unobserveServerCommands;
};

static_assert(sizeof(NetworkServiceV4) == 112);
static_assert(offsetof(NetworkServiceV4, observeServerCommands) == offsetof(D2RL::NetworkService, observeServerCommands));
static_assert(offsetof(NetworkServiceV4, unobserveServerCommands) == offsetof(D2RL::NetworkService, unobserveServerCommands));

// The table with the server command wrappers and without the outgoing client command
// wrappers (128 bytes). A plugin built with SDK 0.4.0 uses this layout.
struct NetworkServiceV5 {
	NetworkServiceV4                     base;
	D2RL::Network::WrapServerCommandFn   wrapServerCommand;
	D2RL::Network::UnwrapServerCommandFn unwrapServerCommand;
};

static_assert(sizeof(NetworkServiceV5) == 128);
static_assert(offsetof(NetworkServiceV5, wrapServerCommand) == offsetof(D2RL::NetworkService, wrapServerCommand));
static_assert(offsetof(NetworkServiceV5, unwrapServerCommand) == offsetof(D2RL::NetworkService, unwrapServerCommand));

static auto __cdecl FakeObserve(const D2RL::PluginContext*, const D2RL::Network::ClientCommandObserverRegistration*, D2RL::Network::ClientCommandObserverHandle* handle) noexcept
	-> D2RL::Network::Result {
	*handle = 7;
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeUnobserve(const D2RL::PluginContext*, D2RL::Network::ClientCommandObserverHandle) noexcept -> D2RL::Network::Result {
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeWrap(const D2RL::PluginContext*, const D2RL::Network::ClientCommandWrapperRegistration*, D2RL::Network::ClientCommandWrapperHandle* handle) noexcept -> D2RL::Network::Result {
	*handle = 9;
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeUnwrap(const D2RL::PluginContext*, D2RL::Network::ClientCommandWrapperHandle) noexcept -> D2RL::Network::Result {
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeObserveServer(const D2RL::PluginContext*, const D2RL::Network::ServerCommandObserverRegistration*, D2RL::Network::ServerCommandObserverHandle* handle) noexcept
	-> D2RL::Network::Result {
	*handle = 11;
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeUnobserveServer(const D2RL::PluginContext*, D2RL::Network::ServerCommandObserverHandle) noexcept -> D2RL::Network::Result {
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeWrapServer(const D2RL::PluginContext*, const D2RL::Network::ServerCommandWrapperRegistration*, D2RL::Network::ServerCommandWrapperHandle* handle) noexcept
	-> D2RL::Network::Result {
	*handle = 13;
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeUnwrapServer(const D2RL::PluginContext*, D2RL::Network::ServerCommandWrapperHandle) noexcept -> D2RL::Network::Result {
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeWrapOutgoing(const D2RL::PluginContext*, const D2RL::Network::OutgoingClientCommandWrapperRegistration*, D2RL::Network::OutgoingClientCommandWrapperHandle* handle) noexcept
	-> D2RL::Network::Result {
	*handle = 15;
	return D2RL::Network::Result::Success;
}

static auto __cdecl FakeUnwrapOutgoing(const D2RL::PluginContext*, D2RL::Network::OutgoingClientCommandWrapperHandle) noexcept -> D2RL::Network::Result {
	return D2RL::Network::Result::Success;
}

static void TestWidgetServiceGrowth() {
	using namespace D2RL;
	WidgetService service {};
	service.serviceVersion = WidgetService::AbiVersion;
	for (const auto end : { WidgetServiceGetAttributeBallStateFieldEnd, WidgetServiceSetImageColorFieldEnd, WidgetServiceResetImageColorFieldEnd }) {
		service.serviceSize = end - 1;
		Check(!HasWidgetServiceField(&service, end), "A partial widget function pointer is unavailable");
		service.serviceSize = end;
		Check(HasWidgetServiceField(&service, end), "A complete widget slot is available at its own field end");
	}
}

static void TestCombatServiceGrowth() {
	using namespace D2RL;
	CombatService service {};
	service.serviceVersion = CombatService::AbiVersion;
	service.serviceSize    = CombatServiceCreateMissileFieldEnd;
	Check(HasCombatServiceField(&service, CombatServiceCreateMissileFieldEnd), "The previous table still offers createMissile");
	Check(!HasCombatServiceField(&service, CombatServiceRegisterMissileCollisionListenerFieldEnd), "The previous table has no collision listener");
	service.serviceSize = CombatServiceRegisterMissileCollisionListenerFieldEnd;
	Check(HasCombatServiceField(&service, CombatServiceRegisterMissileCollisionListenerFieldEnd), "The collision slot is complete");
	Check(!HasCombatServiceField(&service, CombatServiceCreateMissileWithOverridesFieldEnd), "The collision slot does not imply missile overrides");
	service.serviceSize = CombatServiceSize;
	Check(HasCombatServiceField(&service, CombatServiceCreateMissileWithOverridesFieldEnd), "The full table offers missile overrides");

	Combat::TimedStateEvent event {};
	event.structSize = Combat::TimedStateEventReplaceCurseListFieldEnd;
	Check(!Combat::HasTimedStateEventField(&event, Combat::TimedStateEventHitIdFieldEnd), "An exact curse event can lack the burn hit ID");
	event.structSize = Combat::TimedStateEventSize;
	Check(Combat::HasTimedStateEventField(&event, Combat::TimedStateEventHitIdFieldEnd), "The full event includes the burn hit ID");
}

// A plugin built with the new header must check the field end before it calls an
// function of a later version. An old D2RLoader publishes a table of 64, 80, 96, 112,
// or 128 bytes. A new one publishes 144 bytes. The check that every existing plugin
// does, NetworkServiceRequiredSize, must pass for all of them.
static void TestNetworkServiceGrowth() {
	D2RL::NetworkService oldLoader {};
	oldLoader.serviceSize    = sizeof(NetworkServiceV1);
	oldLoader.serviceVersion = D2RL::NetworkService::AbiVersion;
	Check(D2RL::HasNetworkServiceField(&oldLoader, D2RL::NetworkServiceRequiredSize), "A plugin of SDK 0.3.0 accepts the old 64-byte table");
	Check(D2RL::HasNetworkServiceField(&oldLoader, D2RL::NetworkServiceGetPeerPlayerFieldEnd), "The old table has getPeerPlayer");
	Check(!D2RL::HasNetworkServiceField(&oldLoader, D2RL::NetworkServiceObserveClientCommandsFieldEnd), "The old table has no observeClientCommands");
	Check(!D2RL::HasNetworkServiceField(&oldLoader, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd), "The old table has no unobserveClientCommands");

	// A loader with the observer functions and without the wrappers (80 bytes). A
	// plugin that wants the wrappers must see that they are missing.
	D2RL::NetworkService observerLoader {};
	observerLoader.serviceSize             = sizeof(NetworkServiceV2);
	observerLoader.serviceVersion          = D2RL::NetworkService::AbiVersion;
	observerLoader.observeClientCommands   = FakeObserve;
	observerLoader.unobserveClientCommands = FakeUnobserve;
	Check(D2RL::HasNetworkServiceField(&observerLoader, D2RL::NetworkServiceRequiredSize), "A plugin of SDK 0.3.0 accepts the 80-byte table");
	Check(D2RL::HasNetworkServiceField(&observerLoader, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd), "The 80-byte table has the observer functions");
	Check(!D2RL::HasNetworkServiceField(&observerLoader, D2RL::NetworkServiceWrapClientCommandFieldEnd), "The 80-byte table has no wrapClientCommand");
	Check(!D2RL::HasNetworkServiceField(&observerLoader, D2RL::NetworkServiceUnwrapClientCommandFieldEnd), "The 80-byte table has no unwrapClientCommand");

	// A loader with the client command functions and without the server command
	// observers (96 bytes). A plugin that wants the server command observers must see
	// that they are missing, and a plugin that was built before them must still work.
	D2RL::NetworkService clientOnlyLoader {};
	clientOnlyLoader.serviceSize             = sizeof(NetworkServiceV3);
	clientOnlyLoader.serviceVersion          = D2RL::NetworkService::AbiVersion;
	clientOnlyLoader.observeClientCommands   = FakeObserve;
	clientOnlyLoader.unobserveClientCommands = FakeUnobserve;
	clientOnlyLoader.wrapClientCommand       = FakeWrap;
	clientOnlyLoader.unwrapClientCommand     = FakeUnwrap;
	Check(D2RL::HasNetworkServiceField(&clientOnlyLoader, D2RL::NetworkServiceRequiredSize), "A plugin of SDK 0.3.0 accepts the 96-byte table");
	Check(D2RL::HasNetworkServiceField(&clientOnlyLoader, D2RL::NetworkServiceUnwrapClientCommandFieldEnd), "The 96-byte table has the client command functions");
	Check(!D2RL::HasNetworkServiceField(&clientOnlyLoader, D2RL::NetworkServiceObserveServerCommandsFieldEnd), "The 96-byte table has no observeServerCommands");
	Check(!D2RL::HasNetworkServiceField(&clientOnlyLoader, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd), "The 96-byte table has no unobserveServerCommands");

	// A loader with the server command observers and without the server command wrappers
	// (112 bytes). A plugin that wants the server command wrappers must see that they
	// are missing, and a plugin that was built with this header must still work.
	D2RL::NetworkService serverObserverLoader {};
	serverObserverLoader.serviceSize             = sizeof(NetworkServiceV4);
	serverObserverLoader.serviceVersion          = D2RL::NetworkService::AbiVersion;
	serverObserverLoader.observeClientCommands   = FakeObserve;
	serverObserverLoader.unobserveClientCommands = FakeUnobserve;
	serverObserverLoader.wrapClientCommand       = FakeWrap;
	serverObserverLoader.unwrapClientCommand     = FakeUnwrap;
	serverObserverLoader.observeServerCommands   = FakeObserveServer;
	serverObserverLoader.unobserveServerCommands = FakeUnobserveServer;
	Check(D2RL::HasNetworkServiceField(&serverObserverLoader, D2RL::NetworkServiceRequiredSize), "A plugin of SDK 0.3.0 accepts the 112-byte table");
	Check(D2RL::HasNetworkServiceField(&serverObserverLoader, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd), "The 112-byte table has the server command observer functions");
	Check(!D2RL::HasNetworkServiceField(&serverObserverLoader, D2RL::NetworkServiceWrapServerCommandFieldEnd), "The 112-byte table has no wrapServerCommand");
	Check(!D2RL::HasNetworkServiceField(&serverObserverLoader, D2RL::NetworkServiceUnwrapServerCommandFieldEnd), "The 112-byte table has no unwrapServerCommand");

	// The loader of 1.4.0 with the server command wrappers and without the outgoing
	// client command wrappers (128 bytes). A plugin that wants the outgoing wrappers
	// must see that they are missing.
	D2RL::NetworkService serverWrapperLoader {};
	serverWrapperLoader.serviceSize             = sizeof(NetworkServiceV5);
	serverWrapperLoader.serviceVersion          = D2RL::NetworkService::AbiVersion;
	serverWrapperLoader.observeClientCommands   = FakeObserve;
	serverWrapperLoader.unobserveClientCommands = FakeUnobserve;
	serverWrapperLoader.wrapClientCommand       = FakeWrap;
	serverWrapperLoader.unwrapClientCommand     = FakeUnwrap;
	serverWrapperLoader.observeServerCommands   = FakeObserveServer;
	serverWrapperLoader.unobserveServerCommands = FakeUnobserveServer;
	serverWrapperLoader.wrapServerCommand       = FakeWrapServer;
	serverWrapperLoader.unwrapServerCommand     = FakeUnwrapServer;
	Check(D2RL::HasNetworkServiceField(&serverWrapperLoader, D2RL::NetworkServiceUnwrapServerCommandFieldEnd), "The 128-byte table has the server command wrapper functions");
	Check(!D2RL::HasNetworkServiceField(&serverWrapperLoader, D2RL::NetworkServiceWrapOutgoingClientCommandFieldEnd), "The 128-byte table has no wrapOutgoingClientCommand");
	Check(!D2RL::HasNetworkServiceField(&serverWrapperLoader, D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd), "The 128-byte table has no unwrapOutgoingClientCommand");

	D2RL::NetworkService newLoader {};
	newLoader.serviceSize                 = D2RL::NetworkServiceSize;
	newLoader.serviceVersion              = D2RL::NetworkService::AbiVersion;
	newLoader.observeClientCommands       = FakeObserve;
	newLoader.unobserveClientCommands     = FakeUnobserve;
	newLoader.wrapClientCommand           = FakeWrap;
	newLoader.unwrapClientCommand         = FakeUnwrap;
	newLoader.observeServerCommands       = FakeObserveServer;
	newLoader.unobserveServerCommands     = FakeUnobserveServer;
	newLoader.wrapServerCommand           = FakeWrapServer;
	newLoader.unwrapServerCommand         = FakeUnwrapServer;
	newLoader.wrapOutgoingClientCommand   = FakeWrapOutgoing;
	newLoader.unwrapOutgoingClientCommand = FakeUnwrapOutgoing;
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceWrapOutgoingClientCommandFieldEnd), "The new table has wrapOutgoingClientCommand");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd), "The new table has unwrapOutgoingClientCommand");

	// A plugin built with SDK 0.4.0 reads the new table through its own 128-byte layout:
	// the size check that it does passes, and its last function is in the same place.
	const auto* oldView = reinterpret_cast<const NetworkServiceV5*>(&newLoader);
	Check(newLoader.serviceSize >= sizeof(NetworkServiceV5) && oldView->unwrapServerCommand == &FakeUnwrapServer, "A plugin of SDK 0.4.0 still gets the service from the new table");

	// Only the first outgoing wrapper function: a table of 136 bytes has wrap but not unwrap.
	D2RL::NetworkService outgoingWrapOnlyLoader = newLoader;
	outgoingWrapOnlyLoader.serviceSize          = D2RL::NetworkServiceWrapOutgoingClientCommandFieldEnd;
	Check(D2RL::HasNetworkServiceField(&outgoingWrapOnlyLoader, D2RL::NetworkServiceWrapOutgoingClientCommandFieldEnd), "A table of 136 bytes has wrapOutgoingClientCommand");
	Check(!D2RL::HasNetworkServiceField(&outgoingWrapOnlyLoader, D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd), "A table of 136 bytes has no unwrapOutgoingClientCommand");

	D2RL::NetworkService outgoingWrapperLoader = newLoader;
	outgoingWrapperLoader.serviceSize          = D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd;
	Check(D2RL::HasNetworkServiceField(&outgoingWrapperLoader, D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd), "The 144-byte table of SDK 0.5.0 has unwrapOutgoingClientCommand");
	Check(!D2RL::HasNetworkServiceField(&outgoingWrapperLoader, D2RL::NetworkServiceWrapClientCommandSetFieldEnd), "The 144-byte table has no wrapClientCommandSet");
	Check(!D2RL::HasNetworkServiceField(&outgoingWrapperLoader, D2RL::NetworkServiceSendClientCommandFieldEnd), "The 144-byte table has no sendClientCommand");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceSendClientCommandFieldEnd), "The new table has sendClientCommand");

	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceRequiredSize), "A plugin of SDK 0.3.0 accepts the new table");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceObserveClientCommandsFieldEnd), "The new table has observeClientCommands");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd), "The new table has unobserveClientCommands");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceWrapClientCommandFieldEnd), "The new table has wrapClientCommand");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceUnwrapClientCommandFieldEnd), "The new table has unwrapClientCommand");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceObserveServerCommandsFieldEnd), "The new table has observeServerCommands");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd), "The new table has unobserveServerCommands");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceWrapServerCommandFieldEnd), "The new table has wrapServerCommand");
	Check(D2RL::HasNetworkServiceField(&newLoader, D2RL::NetworkServiceUnwrapServerCommandFieldEnd), "The new table has unwrapServerCommand");

	// Only the first server observer function: a table of 104 bytes has observe but not unobserve.
	D2RL::NetworkService serverHalfLoader = newLoader;
	serverHalfLoader.serviceSize          = D2RL::NetworkServiceObserveServerCommandsFieldEnd;
	Check(D2RL::HasNetworkServiceField(&serverHalfLoader, D2RL::NetworkServiceObserveServerCommandsFieldEnd), "A table of 104 bytes has observeServerCommands");
	Check(!D2RL::HasNetworkServiceField(&serverHalfLoader, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd), "A table of 104 bytes has no unobserveServerCommands");

	// Only the first server wrapper function: a table of 120 bytes has wrap but not unwrap.
	D2RL::NetworkService serverWrapOnlyLoader = newLoader;
	serverWrapOnlyLoader.serviceSize          = D2RL::NetworkServiceWrapServerCommandFieldEnd;
	Check(D2RL::HasNetworkServiceField(&serverWrapOnlyLoader, D2RL::NetworkServiceWrapServerCommandFieldEnd), "A table of 120 bytes has wrapServerCommand");
	Check(!D2RL::HasNetworkServiceField(&serverWrapOnlyLoader, D2RL::NetworkServiceUnwrapServerCommandFieldEnd), "A table of 120 bytes has no unwrapServerCommand");

	// Only the first wrapper function: a table of 88 bytes has wrap but not unwrap.
	D2RL::NetworkService wrapOnlyLoader = newLoader;
	wrapOnlyLoader.serviceSize          = D2RL::NetworkServiceWrapClientCommandFieldEnd;
	Check(D2RL::HasNetworkServiceField(&wrapOnlyLoader, D2RL::NetworkServiceWrapClientCommandFieldEnd), "A table of 88 bytes has wrapClientCommand");
	Check(!D2RL::HasNetworkServiceField(&wrapOnlyLoader, D2RL::NetworkServiceUnwrapClientCommandFieldEnd), "A table of 88 bytes has no unwrapClientCommand");

	// Only the first observer function: a table of 72 bytes has observe but not unobserve.
	D2RL::NetworkService halfLoader = newLoader;
	halfLoader.serviceSize          = D2RL::NetworkServiceObserveClientCommandsFieldEnd;
	Check(D2RL::HasNetworkServiceField(&halfLoader, D2RL::NetworkServiceObserveClientCommandsFieldEnd), "A table of 72 bytes has observeClientCommands");
	Check(!D2RL::HasNetworkServiceField(&halfLoader, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd), "A table of 72 bytes has no unobserveClientCommands");

	// A wrong ABI version never passes, also for the old fields.
	D2RL::NetworkService otherAbi = newLoader;
	otherAbi.serviceVersion       = D2RL::NetworkService::AbiVersion + 1;
	Check(!D2RL::HasNetworkServiceField(&otherAbi, D2RL::NetworkServiceRequiredSize), "Another ABI version does not pass");

	// The registration function pointers have the calling convention that the loader uses.
	D2RL::Network::ClientCommandObserverRegistration registration {};
	D2RL::Network::ClientCommandObserverHandle       handle = D2RL::Network::InvalidClientCommandObserverHandle;
	Check(newLoader.observeClientCommands(nullptr, &registration, &handle) == D2RL::Network::Result::Success && handle == 7, "The observe function pointer calls through");
	Check(newLoader.unobserveClientCommands(nullptr, handle) == D2RL::Network::Result::Success, "The unobserve function pointer calls through");

	D2RL::Network::ClientCommandWrapperRegistration wrapperRegistration {};
	D2RL::Network::ClientCommandWrapperHandle       wrapperHandle = D2RL::Network::InvalidClientCommandWrapperHandle;
	Check(newLoader.wrapClientCommand(nullptr, &wrapperRegistration, &wrapperHandle) == D2RL::Network::Result::Success && wrapperHandle == 9, "The wrap function pointer calls through");
	Check(newLoader.unwrapClientCommand(nullptr, wrapperHandle) == D2RL::Network::Result::Success, "The unwrap function pointer calls through");

	D2RL::Network::ServerCommandObserverRegistration serverRegistration {};
	D2RL::Network::ServerCommandObserverHandle       serverHandle = D2RL::Network::InvalidServerCommandObserverHandle;
	Check(newLoader.observeServerCommands(nullptr, &serverRegistration, &serverHandle) == D2RL::Network::Result::Success && serverHandle == 11, "The server observe function pointer calls through");
	Check(newLoader.unobserveServerCommands(nullptr, serverHandle) == D2RL::Network::Result::Success, "The server unobserve function pointer calls through");

	D2RL::Network::ServerCommandWrapperRegistration serverWrapperRegistration {};
	D2RL::Network::ServerCommandWrapperHandle       serverWrapperHandle = D2RL::Network::InvalidServerCommandWrapperHandle;
	Check(newLoader.wrapServerCommand(nullptr, &serverWrapperRegistration, &serverWrapperHandle) == D2RL::Network::Result::Success && serverWrapperHandle == 13,
		"The server wrap function pointer calls through");
	Check(newLoader.unwrapServerCommand(nullptr, serverWrapperHandle) == D2RL::Network::Result::Success, "The server unwrap function pointer calls through");

	D2RL::Network::OutgoingClientCommandWrapperRegistration outgoingRegistration {};
	D2RL::Network::OutgoingClientCommandWrapperHandle       outgoingHandle = D2RL::Network::InvalidOutgoingClientCommandWrapperHandle;
	Check(newLoader.wrapOutgoingClientCommand(nullptr, &outgoingRegistration, &outgoingHandle) == D2RL::Network::Result::Success && outgoingHandle == 15,
		"The outgoing wrap function pointer calls through");
	Check(newLoader.unwrapOutgoingClientCommand(nullptr, outgoingHandle) == D2RL::Network::Result::Success, "The outgoing unwrap function pointer calls through");
}

// A wrapper as a plugin writes it: it calls callNext through the request and
// returns an outcome. The fake callNext stands in for D2RLoader.
static auto __cdecl FakeCallNext(const D2RL::Network::ClientCommandRequest* request) noexcept -> int64_t {
	return request->callNextToken == 77 ? 5 : D2RL::Network::ClientCommandCallNextError;
}

static auto __cdecl PassThroughWrapper(const D2RL::PluginContext*, const D2RL::Network::ClientCommandRequest* request, void* userData) noexcept -> D2RL::Network::ClientCommandOutcome {
	auto* seen = static_cast<int64_t*>(userData);
	*seen      = request->callNext(request);
	return D2RL::Network::ClientCommandOutcome::PassThrough;
}

static void TestWrapperTypes() {
	using namespace D2RL::Network;

	const std::array<uint8_t, 9> bytes { 0x47, 0xF4, 0x01, 0x00, 0x00, 0x78, 0x00, 0x00, 0x00 };
	ClientCommandRequest         request {
		.structSize    = ClientCommandRequestSize,
		.opcode        = bytes[0],
		.clientId      = 3,
		.size          = static_cast<uint32_t>(bytes.size()),
		.player        = 11,
		.bytes         = bytes.data(),
		.callNext      = FakeCallNext,
		.callNextToken = 77,
	};

	int64_t                                seen = 0;
	const ClientCommandWrapperRegistration registration {
		.structSize = ClientCommandWrapperRegistrationSize,
		.opcode     = D2RL::ClientCommands::DropGoldOpcode,
		.callback   = PassThroughWrapper,
		.userData   = &seen,
	};

	Check(registration.callback(nullptr, &request, registration.userData) == ClientCommandOutcome::PassThrough, "A wrapper callback returns its outcome through the registration");
	Check(seen == 5, "callNext of the request returns the result of the layer below");
	request.callNextToken = 78;
	(void)registration.callback(nullptr, &request, registration.userData);
	Check(seen == ClientCommandCallNextError, "callNext returns the error value when the layer is not active");

	Check(HasClientCommandRequestField(&request, ClientCommandRequestRequiredSize), "A request of the full size has all fields");
	Check(!HasClientCommandRequestField(nullptr, ClientCommandRequestRequiredSize), "A null request has no fields");
	request.structSize = offsetof(ClientCommandRequest, callNext);
	Check(!HasClientCommandRequestField(&request, ClientCommandRequestRequiredSize), "A short request has no callNextToken field");
	Check(HasClientCommandRequestField(&request, offsetof(ClientCommandRequest, callNext)), "A short request has the fields before callNext");
}

// A server command wrapper as a plugin writes it. The fake callNext stands in for
// D2RLoader: it knows the token of the active layer.
static auto __cdecl FakeServerCallNext(const D2RL::Network::ServerCommandRequest* request) noexcept -> int64_t {
	return request->callNextToken == 88 ? 0 : D2RL::Network::ServerCommandCallNextError;
}

struct ServerWrapperSeen {
	int64_t  result = -1;
	uint32_t opcode = 0;
	uint32_t size   = 0;
};

static auto __cdecl PassThroughServerWrapper(const D2RL::PluginContext*, const D2RL::Network::ServerCommandRequest* request, void* userData) noexcept -> D2RL::Network::ServerCommandOutcome {
	auto* seen   = static_cast<ServerWrapperSeen*>(userData);
	seen->opcode = request->opcode;
	seen->size   = request->size;
	seen->result = request->callNext(request);
	return D2RL::Network::ServerCommandOutcome::PassThrough;
}

static auto __cdecl VetoServerWrapper(const D2RL::PluginContext*, const D2RL::Network::ServerCommandRequest*, void*) noexcept -> D2RL::Network::ServerCommandOutcome {
	return D2RL::Network::ServerCommandOutcome::Rejected;
}

static void TestServerWrapperTypes() {
	using namespace D2RL::Network;

	const std::array<uint8_t, 8> bytes { 0x2C, 0x00, 0x15, 0x00, 0x00, 0x00, 0x1B, 0x00 };
	ServerCommandRequest         request {
		.structSize    = ServerCommandRequestSize,
		.opcode        = bytes[0],
		.size          = static_cast<uint32_t>(bytes.size()),
		.player        = 11,
		.bytes         = bytes.data(),
		.callNext      = FakeServerCallNext,
		.callNextToken = 88,
	};

	ServerWrapperSeen                      seen;
	const ServerCommandWrapperRegistration registration {
		.structSize = ServerCommandWrapperRegistrationSize,
		.opcode     = D2RL::ServerCommands::PlaySoundOpcode,
		.callback   = PassThroughServerWrapper,
		.userData   = &seen,
	};

	Check(registration.callback(nullptr, &request, registration.userData) == ServerCommandOutcome::PassThrough, "A server wrapper callback returns its outcome through the registration");
	Check(seen.result == 0 && seen.opcode == 0x2C && seen.size == 8, "callNext of the server request returns the result of the layer below, and the request shows the command");
	request.callNextToken = 89;
	(void)registration.callback(nullptr, &request, registration.userData);
	Check(seen.result == ServerCommandCallNextError, "callNext returns the error value when the layer is not active");

	const ServerCommandWrapperRegistration veto {
		.structSize = ServerCommandWrapperRegistrationSize,
		.opcode     = D2RL::ServerCommands::CorrectPathOpcode,
		.callback   = VetoServerWrapper,
	};
	Check(veto.callback(nullptr, &request, nullptr) == ServerCommandOutcome::Rejected, "A server wrapper can return Rejected");
	Check(veto.userData == nullptr, "A designated initializer leaves userData empty");

	Check(HasServerCommandRequestField(&request, ServerCommandRequestRequiredSize), "A server request of the full size has all fields");
	Check(!HasServerCommandRequestField(nullptr, ServerCommandRequestRequiredSize), "A null server request has no fields");
	request.structSize = offsetof(ServerCommandRequest, callNext);
	Check(!HasServerCommandRequestField(&request, ServerCommandRequestRequiredSize), "A short server request has no callNextToken field");
	Check(HasServerCommandRequestField(&request, offsetof(ServerCommandRequest, callNext)), "A short server request has the fields before callNext");
}

// An outgoing client command wrapper as a plugin writes it: it refuses a deposit into
// the Advanced Stash, and lets every other command pass. The fake callNext stands in
// for D2RLoader.
static auto __cdecl FakeOutgoingCallNext(const D2RL::Network::OutgoingClientCommandRequest* request) noexcept -> int64_t {
	return request->callNextToken == 99 ? 0 : D2RL::Network::OutgoingClientCommandCallNextError;
}

static auto __cdecl RefuseDepositWrapper(const D2RL::PluginContext*, const D2RL::Network::OutgoingClientCommandRequest* request, void* userData) noexcept
	-> D2RL::Network::OutgoingClientCommandOutcome {
	using namespace D2RL::ClientCommands;

	if (request->size != AdvancedStashItemCommandSize) return D2RL::Network::OutgoingClientCommandOutcome::Done;

	AdvancedStashItemCommand command {};
	std::memcpy(&command, request->bytes, sizeof(command));
	if (command.subcommand == AdvancedStashMove) return D2RL::Network::OutgoingClientCommandOutcome::Rejected;

	auto* seen = static_cast<int64_t*>(userData);
	*seen      = request->callNext(request);
	return D2RL::Network::OutgoingClientCommandOutcome::PassThrough;
}

static void TestOutgoingWrapperTypes() {
	using namespace D2RL::Network;

	std::array<uint8_t, D2RL::ClientCommands::AdvancedStashItemCommandSize> bytes { D2RL::ClientCommands::AdvancedStashItemOpcode, static_cast<uint8_t>(D2RL::ClientCommands::AdvancedStashTakeOne) };
	OutgoingClientCommandRequest                                            request {
		.structSize    = OutgoingClientCommandRequestSize,
		.opcode        = bytes[0],
		.size          = static_cast<uint32_t>(bytes.size()),
		.player        = 11,
		.bytes         = bytes.data(),
		.callNext      = FakeOutgoingCallNext,
		.callNextToken = 99,
	};

	int64_t                                        seen = -1;
	const OutgoingClientCommandWrapperRegistration registration {
		.structSize = OutgoingClientCommandWrapperRegistrationSize,
		.opcode     = D2RL::ClientCommands::AdvancedStashItemOpcode,
		.callback   = RefuseDepositWrapper,
		.userData   = &seen,
	};

	Check(registration.callback(nullptr, &request, registration.userData) == OutgoingClientCommandOutcome::PassThrough && seen == 0, "An outgoing wrapper lets a command pass with callNext");
	bytes[1] = static_cast<uint8_t>(D2RL::ClientCommands::AdvancedStashMove);
	seen     = -1;
	Check(registration.callback(nullptr, &request, registration.userData) == OutgoingClientCommandOutcome::Rejected && seen == -1, "An outgoing wrapper stops a deposit without callNext");

	Check(HasOutgoingClientCommandRequestField(&request, OutgoingClientCommandRequestRequiredSize), "An outgoing request of the full size has all fields");
	Check(!HasOutgoingClientCommandRequestField(nullptr, OutgoingClientCommandRequestRequiredSize), "A null outgoing request has no fields");
	request.structSize = offsetof(OutgoingClientCommandRequest, callNext);
	Check(!HasOutgoingClientCommandRequestField(&request, OutgoingClientCommandRequestRequiredSize), "A short outgoing request has no callNextToken field");
}

static void TestOpcodeMask() {
	using namespace D2RL::ClientCommands;

	OpcodeMask mask {};
	for (uint32_t opcode = 0; opcode < OpcodeCount; ++opcode) {
		Check(!HasOpcode(mask, static_cast<uint8_t>(opcode)), "A new mask holds no opcode");
	}

	// Set every opcode on its own: only that bit may change.
	for (uint32_t opcode = 0; opcode < OpcodeCount; ++opcode) {
		OpcodeMask single {};
		SetOpcode(&single, static_cast<uint8_t>(opcode));
		uint32_t count = 0;
		for (uint32_t other = 0; other < OpcodeCount; ++other) {
			count += HasOpcode(single, static_cast<uint8_t>(other)) ? 1U : 0U;
		}
		Check(count == 1 && HasOpcode(single, static_cast<uint8_t>(opcode)), "SetOpcode sets exactly one bit");
		ClearOpcode(&single, static_cast<uint8_t>(opcode));
		Check(single.words[0] == 0 && single.words[1] == 0 && single.words[2] == 0 && single.words[3] == 0, "ClearOpcode clears that bit");
	}

	SetOpcode(&mask, StatChangeOpcode);
	SetOpcode(&mask, DropGoldOpcode);
	SetOpcode(&mask, DropGoldOpcode);
	Check(HasOpcode(mask, 0x3A) && HasOpcode(mask, 0x47) && !HasOpcode(mask, 0x3B) && !HasOpcode(mask, 0x46), "A mask holds the opcodes that were set");
	ClearOpcode(&mask, StatChangeOpcode);
	Check(!HasOpcode(mask, 0x3A) && HasOpcode(mask, 0x47), "ClearOpcode removes only its opcode");
	ClearOpcode(&mask, StatChangeOpcode);
	Check(!HasOpcode(mask, 0x3A), "ClearOpcode of an opcode that is not set changes nothing");

	const OpcodeMask built = MakeOpcodeMask(StatChangeOpcode, DropGoldOpcode, ClientShareOpcode, DebugDataRequestOpcode, SetChronicleCosmeticsOpcode);
	for (const uint32_t opcode : { 0x3AU, 0x47U, 0x61U, 0x62U, 0x65U }) {
		Check(HasOpcode(built, static_cast<uint8_t>(opcode)), "MakeOpcodeMask holds each given opcode");
	}
	uint32_t total = 0;
	for (uint32_t opcode = 0; opcode < OpcodeCount; ++opcode) {
		total += HasOpcode(built, static_cast<uint8_t>(opcode)) ? 1U : 0U;
	}
	Check(total == 5, "MakeOpcodeMask holds only the given opcodes");
}

// The flags and the event check helpers.
static void TestClientCommandHelpers() {
	using D2RL::Network::ClientCommandFlags;
	constexpr auto both = ClientCommandFlags::Handled | ClientCommandFlags::Dropped;
	Check(D2RL::Network::HasClientCommandFlag(both, ClientCommandFlags::Handled), "The flags hold Handled");
	Check(D2RL::Network::HasClientCommandFlag(both, ClientCommandFlags::Dropped), "The flags hold Dropped");
	Check(!D2RL::Network::HasClientCommandFlag(both, ClientCommandFlags::Ignored), "The flags do not hold Ignored");
	Check(!D2RL::Network::HasClientCommandFlag(ClientCommandFlags::None, ClientCommandFlags::Handled), "None holds no flag");

	D2RL::Network::ClientCommandEvent event {};
	Check(!D2RL::Network::HasClientCommandEventField(&event, D2RL::Network::ClientCommandEventRequiredSize), "An event with structSize 0 has no fields");
	event.structSize = D2RL::Network::ClientCommandEventSize;
	Check(D2RL::Network::HasClientCommandEventField(&event, D2RL::Network::ClientCommandEventRequiredSize), "An event of the full size has all fields");
	Check(!D2RL::Network::HasClientCommandEventField(nullptr, D2RL::Network::ClientCommandEventRequiredSize), "A null event has no fields");
	event.structSize = 36;
	Check(!D2RL::Network::HasClientCommandEventField(&event, D2RL::Network::ClientCommandEventRequiredSize), "A short event has no flags field");
}

// The flags and the event check helpers of the server command observers.
static void TestServerCommandHelpers() {
	using D2RL::Network::ServerCommandFlags;
	constexpr auto both = ServerCommandFlags::Handled | ServerCommandFlags::Dropped;
	Check(D2RL::Network::HasServerCommandFlag(both, ServerCommandFlags::Handled), "The server flags hold Handled");
	Check(D2RL::Network::HasServerCommandFlag(both, ServerCommandFlags::Dropped), "The server flags hold Dropped");
	Check(!D2RL::Network::HasServerCommandFlag(both, ServerCommandFlags::Ignored), "The server flags do not hold Ignored");
	Check(!D2RL::Network::HasServerCommandFlag(ServerCommandFlags::None, ServerCommandFlags::Handled), "None holds no server flag");

	D2RL::Network::ServerCommandEvent event {};
	Check(!D2RL::Network::HasServerCommandEventField(&event, D2RL::Network::ServerCommandEventRequiredSize), "A server event with structSize 0 has no fields");
	event.structSize = D2RL::Network::ServerCommandEventSize;
	Check(D2RL::Network::HasServerCommandEventField(&event, D2RL::Network::ServerCommandEventRequiredSize), "A server event of the full size has all fields");
	Check(!D2RL::Network::HasServerCommandEventField(nullptr, D2RL::Network::ServerCommandEventRequiredSize), "A null server event has no fields");
	event.structSize = 28;
	Check(!D2RL::Network::HasServerCommandEventField(&event, D2RL::Network::ServerCommandEventRequiredSize), "A short server event has no flags field");
	Check(D2RL::Network::HasServerCommandEventField(&event, offsetof(D2RL::Network::ServerCommandEvent, flags)), "A short server event has the fields before flags");
}

// The mask names of ServerCommands work on the same mask as the client command
// observers, and AllGameOpcodes holds the opcodes 0x00 to 0xAE and no other.
static void TestServerOpcodeMask() {
	using namespace D2RL::ServerCommands;

	uint32_t         total = 0;
	const OpcodeMask all   = AllGameOpcodes();
	for (uint32_t opcode = 0; opcode < D2RL::ClientCommands::OpcodeCount; ++opcode) {
		const bool has  = HasOpcode(all, static_cast<uint8_t>(opcode));
		total          += has ? 1U : 0U;
		Check(has == (opcode < GameOpcodeCount), "AllGameOpcodes holds exactly the opcodes below 0xAF");
	}
	Check(total == GameOpcodeCount, "AllGameOpcodes holds 175 opcodes");

	OpcodeMask mask = MakeOpcodeMask(CorrectPathOpcode, PlaySoundOpcode);
	Check(HasOpcode(mask, 0x2B) && HasOpcode(mask, 0x2C) && !HasOpcode(mask, 0x2A) && !HasOpcode(mask, 0x2D), "MakeOpcodeMask of ServerCommands holds the given opcodes");
	ClearOpcode(&mask, CorrectPathOpcode);
	SetOpcode(&mask, 0x00);
	Check(!HasOpcode(mask, 0x2B) && HasOpcode(mask, 0x2C) && HasOpcode(mask, 0x00), "SetOpcode and ClearOpcode of ServerCommands change one bit");
}

// An observer as a plugin writes it. It copies the event and the bytes.
struct ServerSeen {
	uint32_t                          calls = 0;
	std::array<uint8_t, 8>            bytes {};
	D2RL::Network::ServerCommandFlags flags = D2RL::Network::ServerCommandFlags::None;
	D2RL::Network::ServerCommandOwner owner = D2RL::Network::ServerCommandOwner::Native;
	uint32_t                          size  = 0;
};

static void __cdecl SeeServerCommand(const D2RL::PluginContext*, const D2RL::Network::ServerCommandEvent* event, void* userData) noexcept {
	if (!D2RL::Network::HasServerCommandEventField(event, D2RL::Network::ServerCommandEventRequiredSize)) return;

	auto* seen = static_cast<ServerSeen*>(userData);
	++seen->calls;
	seen->size  = event->size;
	seen->flags = event->flags;
	seen->owner = event->owner;
	std::memcpy(seen->bytes.data(), event->bytes, std::min<size_t>(event->size, seen->bytes.size()));
}

static void TestServerObserverCallback() {
	using namespace D2RL::Network;

	const std::array<uint8_t, 8> bytes { 0x2C, 0x00, 0x15, 0x00, 0x00, 0x00, 0x1B, 0x00 };
	const ServerCommandEvent     event {
		.structSize = ServerCommandEventSize,
		.opcode     = bytes[0],
		.size       = static_cast<uint32_t>(bytes.size()),
		.bytes      = bytes.data(),
		.owner      = ServerCommandOwner::Native,
		.flags      = ServerCommandFlags::Handled,
	};

	ServerSeen                              seen;
	const ServerCommandObserverRegistration registration {
		.structSize = ServerCommandObserverRegistrationSize,
		.opcodes    = D2RL::ServerCommands::MakeOpcodeMask(D2RL::ServerCommands::PlaySoundOpcode),
		.callback   = SeeServerCommand,
		.userData   = &seen,
	};
	registration.callback(nullptr, &event, registration.userData);
	Check(seen.calls == 1 && seen.size == 8 && seen.bytes == bytes, "A server observer callback gets the event and the bytes through the registration");
	Check(seen.owner == ServerCommandOwner::Native && HasServerCommandFlag(seen.flags, ServerCommandFlags::Handled), "A server observer callback gets the owner and the flags");
	Check(registration.flags == 0, "A designated initializer leaves the registration flags at 0");
}

// The documented examples of server_commands.h, decoded from raw bytes.
static void TestServerCommandLayouts() {
	using namespace D2RL::ServerCommands;

	// A path of 3 points: the start is tile 100,200, and the points follow.
	std::array<uint8_t, 206> pathBytes {};
	pathBytes[0]  = 0x2B;
	pathBytes[1]  = 100;  // start.x
	pathBytes[3]  = 200;  // start.y
	pathBytes[5]  = 3;    // pointCount
	pathBytes[6]  = 101;  // points[0].x
	pathBytes[8]  = 201;  // points[0].y
	pathBytes[14] = 0x02; // points[2].x = 0x0102
	pathBytes[15] = 0x01;
	pathBytes[16] = 0x04; // points[2].y = 0x0304
	pathBytes[17] = 0x03;
	CorrectPathCommand path {};
	std::memcpy(&path, pathBytes.data(), sizeof(path));
	Check(path.opcode == CorrectPathOpcode && path.start.x == 100 && path.start.y == 200 && path.pointCount == 3, "CorrectPathCommand decodes the start and the count");
	Check(path.points[0].x == 101 && path.points[0].y == 201 && path.points[2].x == 0x0102 && path.points[2].y == 0x0304, "CorrectPathCommand decodes the points");

	// A sound of a player: unit type 0, unit ID 0x15, sound ID 27.
	const std::array<uint8_t, 8> soundBytes { 0x2C, 0x00, 0x15, 0x00, 0x00, 0x00, 0x1B, 0x00 };
	PlaySoundCommand             sound {};
	std::memcpy(&sound, soundBytes.data(), sizeof(sound));
	Check(sound.opcode == PlaySoundOpcode && sound.unitType == 0 && sound.unitId == 0x15 && sound.soundId == 27, "PlaySoundCommand decodes the documented example");

	// The monster 0x2A jumps to the tile 5120,5730 (0x1400,0x1662).
	const std::array<uint8_t, 11> warpBytes { 0x15, 0x01, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x14, 0x62, 0x16, 0x00 };
	WarpXYCommand                 warp {};
	std::memcpy(&warp, warpBytes.data(), sizeof(warp));
	Check(warp.opcode == WarpXYOpcode && warp.unitType == 1 && warp.unitId == 0x2A && warp.x == 5'120 && warp.y == 5'730 && warp.flags == 0, "WarpXYCommand decodes the documented example");
}

// The documented examples of client_commands.h, decoded from raw bytes.
static void TestClientCommandLayouts() {
	using namespace D2RL::ClientCommands;

	// 500 gold carried, drop 120.
	const std::array<uint8_t, 9> dropBytes { 0x47, 0xF4, 0x01, 0x00, 0x00, 0x78, 0x00, 0x00, 0x00 };
	DropGoldCommand              drop {};
	std::memcpy(&drop, dropBytes.data(), sizeof(drop));
	Check(drop.opcode == DropGoldOpcode && drop.claimedGold == 500 && drop.amount == 120, "DropGoldCommand decodes the documented example");

	// 5 points of Vitality.
	const std::array<uint8_t, 5> statBytes { 0x3A, 0x03, 0x00, 0x04, 0x00 };
	StatChangeCommand            stat {};
	std::memcpy(&stat, statBytes.data(), sizeof(stat));
	Check(stat.opcode == StatChangeOpcode && stat.statId == 3 && stat.countMinusOne == 4, "StatChangeCommand decodes the documented example");

	const std::array<uint8_t, 13> debugBytes { 0x62, 0x03, 0x00, 0x00, 0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0x09, 0x00, 0x00, 0x00 };
	DebugDataRequestCommand       debug {};
	std::memcpy(&debug, debugBytes.data(), sizeof(debug));
	Check(debug.opcode == DebugDataRequestOpcode && debug.category == 3 && static_cast<int32_t>(debug.argument1) == -2 && debug.argument2 == 9, "DebugDataRequestCommand decodes a category 3 request");

	// One item of the stack 412 comes out of the stash 90 and goes to the inventory.
	const std::array<uint8_t, 25> stashBytes { 0x63, 0x01, 0x00, 0x00, 0x00, 0x9C, 0x01, 0x00, 0x00, 0x5A, 0x00, 0x00, 0x00, 0x01 };
	AdvancedStashItemCommand      stash {};
	std::memcpy(&stash, stashBytes.data(), sizeof(stash));
	Check(stash.opcode == AdvancedStashItemOpcode && stash.subcommand == AdvancedStashTakeOne && stash.itemId == 412 && stash.stashId == 90,
		"AdvancedStashItemCommand decodes the IDs of the documented example");
	Check(stash.param0 == AdvancedStashTakeToInventory && stash.param1 == 0 && stash.param2 == 0, "AdvancedStashItemCommand decodes the parameters of the documented example");

	const std::array<uint8_t, 13> cosmeticBytes { 0x65, 0xDA, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	SetChronicleCosmeticsCommand  cosmetic {};
	std::memcpy(&cosmetic, cosmeticBytes.data(), sizeof(cosmetic));
	Check(cosmetic.opcode == SetChronicleCosmeticsOpcode && cosmetic.stateId == 218 && cosmetic.selectedValue == 1 && cosmetic.auxiliaryFlag == 0, "SetChronicleCosmeticsCommand decodes state 218");

	// 8 bytes in total: the length byte is 2.
	const std::array<uint8_t, 8> shareBytes { 0x61, 0x01, 0x02, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE };
	ClientShareCommandHeader     share {};
	std::memcpy(&share, shareBytes.data(), sizeof(share));
	Check(share.opcode == ClientShareOpcode && share.shareType == 1 && share.payloadLength == 2 && shareBytes.size() == 4U * share.payloadLength,
		"ClientShareCommandHeader decodes the documented size rule");
}

// The version of the running D2RLoader. A loader before 1.4.1 leaves both fields zero.
static void TestLoaderVersion() {
	D2RL::PluginContext context { .contextSize = D2RL::PluginContextSize };
	Check(D2RL::GetLoaderVersionNumber(&context) == 0 && D2RL::GetLoaderVersion(&context) == nullptr, "A loader before 1.4.1 gives 0 and null");

	context.loaderVersionNumber = D2RL::MakeLoaderVersionNumber(1, 4, 1);
	context.loaderVersion       = "1.4.1";
	Check(D2RL::GetLoaderVersionNumber(&context) == 0x010401 && std::strcmp(D2RL::GetLoaderVersion(&context), "1.4.1") == 0, "The helpers read the number and the text");
	Check(D2RL::GetLoaderVersionNumber(nullptr) == 0 && D2RL::GetLoaderVersion(nullptr) == nullptr, "A null context gives 0 and null");
}

static void TestPluginLoadServiceGrowth() {
	D2RL::PluginCommunicationService list { .serviceSize = 64, .serviceVersion = D2RL::PluginCommunicationService::AbiVersion };
	Check(D2RL::HasPluginCommunicationServiceField(&list, D2RL::PluginCommunicationServiceForEachPluginFieldEnd), "The earlier table still has the live list");
	Check(!D2RL::HasPluginCommunicationServiceField(&list, D2RL::PluginCommunicationServiceForEachPluginLoadResultFieldEnd), "The earlier table has no final results");
	list.serviceSize = D2RL::PluginCommunicationServiceSize;
	Check(D2RL::HasPluginCommunicationServiceField(&list, D2RL::PluginCommunicationServiceForEachPluginLoadResultFieldEnd), "The new table has the final results");

	D2RL::LifecycleService events { .serviceSize = 136, .serviceVersion = D2RL::LifecycleService::AbiVersion };
	Check(D2RL::HasLifecycleServiceField(&events, D2RL::LifecycleServiceRegisterPlayerResurrectedListenerFieldEnd), "The earlier table still has player resurrection");
	Check(!D2RL::HasLifecycleServiceField(&events, D2RL::LifecycleServiceRegisterPluginLoadCompleteListenerFieldEnd), "The earlier table has no plugin load notice");
	events.serviceSize = D2RL::LifecycleServiceSize;
	Check(D2RL::HasLifecycleServiceField(&events, D2RL::LifecycleServiceRegisterPluginLoadCompleteListenerFieldEnd), "The new table has the plugin load notice");
}

auto main() -> int {
	TestPluginLoadServiceGrowth();
	TestLoaderVersion();
	TestNetworkServiceGrowth();
	TestCombatServiceGrowth();
	TestWidgetServiceGrowth();
	TestWrapperTypes();
	TestServerWrapperTypes();
	TestOutgoingWrapperTypes();
	TestOpcodeMask();
	TestClientCommandHelpers();
	TestClientCommandLayouts();
	TestServerCommandHelpers();
	TestServerOpcodeMask();
	TestServerObserverCallback();
	TestServerCommandLayouts();
	TestService<D2RL::ChatCommandService>(22);
	TestService<D2RL::CombatService>(23);
	TestService<D2RL::CustomTableService>(3);
	TestService<D2RL::DataTableService>(8);
	TestService<D2RL::DiagnosticsService>(10);
	TestService<D2RL::EncounterService>(18);
	TestService<D2RL::GameFunctionService>(30);
	TestService<D2RL::GameRuleService>(11);
	TestService<D2RL::GraphicsService>(31);
	TestService<D2RL::HttpService>(16);
	TestService<D2RL::InputService>(7);
	TestService<D2RL::InventoryService>(5);
	TestService<D2RL::ItemService>(15);
	TestService<D2RL::ItemInteractionService>(17);
	TestService<D2RL::LifecycleService>(1);
	TestService<D2RL::LocalizationService>(14);
	TestService<D2RL::NetworkService>(6);
	TestService<D2RL::OverlayService>(20);
	TestService<D2RL::PluginCommunicationService>(21);
	TestService<D2RL::PanelService>(4);
	TestService<D2RL::ResourceService>(2);
	TestService<D2RL::SharedEventService>(9);
	TestService<D2RL::StatService>(24);
	TestService<D2RL::UnitService>(25);
	TestService<D2RL::SkillService>(26);
	TestService<D2RL::PluginDataService>(27);
	TestService<D2RL::SoundService>(29);
	TestService<D2RL::ThreadService>(13);
	TestService<D2RL::WidgetService>(12);
	TestService<D2RL::WorldService>(28);
	TestRawQuery();
	TestPluginServiceLease();
	TestCallThroughCheck();
	return failures == 0 ? 0 : 1;
}
