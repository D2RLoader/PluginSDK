#include <D2RLPlugin/api.h>
#include <array>
#include <cstddef>
#include <cstdio>
#include <vector>

static constexpr D2RL::PluginInfo DataTablesPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "data-tables-sample",
	.name        = "Data Tables Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Reads compiled Excel tables after each load.",
	.flags       = D2RL::PluginFlags::Shared,
};

#pragma pack(push, 1)

struct OfferRow {
	char     itemCode[4];
	uint32_t price;
	int16_t  adjustment;
};

#pragma pack(pop)

static_assert(sizeof(OfferRow) == 10 && offsetof(OfferRow, adjustment) == 8);

static constexpr char OfferTableText[] = "item\tprice\tadjustment\nr01\t3\t-2\ncap\t25\t5\n";

static constexpr std::array<D2RL::CustomTables::ColumnDefinition, 3> OfferColumns {
	D2RL::CustomTables::ColumnDefinition {
										  .structSize = D2RL::CustomTables::ColumnDefinitionSize,
										  .name       = "item",
										  .type       = D2RL::CustomTables::ColumnType::Ascii,
										  .offset     = static_cast<uint32_t>(offsetof(OfferRow, itemCode)),
										  .length     = sizeof(OfferRow::itemCode),
										  },
	D2RL::CustomTables::ColumnDefinition {
										  .structSize = D2RL::CustomTables::ColumnDefinitionSize,
										  .name       = "price",
										  .type       = D2RL::CustomTables::ColumnType::Dword,
										  .offset     = static_cast<uint32_t>(offsetof(OfferRow, price)),
										  },
	D2RL::CustomTables::ColumnDefinition {
										  .structSize = D2RL::CustomTables::ColumnDefinitionSize,
										  .name       = "adjustment",
										  .type       = D2RL::CustomTables::ColumnType::Int16,
										  .offset     = static_cast<uint32_t>(offsetof(OfferRow, adjustment)),
										  },
};

static const D2RL::DataTableService*   dataTables;
static const D2RL::CustomTableService* customTables;
static D2RL::CustomTables::TableHandle offerTable = D2RL::CustomTables::InvalidHandle;

static auto ReportLevels(const D2RL::PluginContext* context, uint64_t expectedRevision) noexcept -> bool {
	D2RL::DataTables::TableView levels {
		.structSize = D2RL::DataTables::TableViewSize,
		.bank       = D2RL::DataTables::Bank::Rotw,
	};
	const auto tableResult = dataTables->getTable(context, D2RL::DataTables::Bank::Rotw, D2RL::DataTables::TableId::Levels, &levels);
	if (tableResult != D2RL::DataTables::Result::Success || levels.revision != expectedRevision) {
		return false;
	}

	D2RL::DataTables::RowView level {
		.structSize = D2RL::DataTables::RowViewSize,
		.bank       = D2RL::DataTables::Bank::Rotw,
	};
	const auto rowResult = dataTables->findRowById(context, D2RL::DataTables::Bank::Rotw, D2RL::DataTables::TableId::Levels, 124, &level);
	if (rowResult != D2RL::DataTables::Result::Success || level.revision != expectedRevision) {
		return false;
	}

	const auto revision = static_cast<unsigned long long>(levels.revision);
	char       message[192] {};
	std::snprintf(message, sizeof(message), "RotW Levels has %u compiled rows of %u bytes; level 124 is row %u (revision %llu).", levels.rowCount, levels.rowSize, level.rowIndex, revision);
	context->LogInfo(message);
	return true;
}

static auto ReportTreasureClasses(const D2RL::PluginContext* context, uint64_t expectedRevision) noexcept -> bool {
	D2RL::DataTables::TableView treasureClasses {
		.structSize = D2RL::DataTables::TableViewSize,
		.bank       = D2RL::DataTables::Bank::Rotw,
	};
	const auto tableResult = dataTables->getTable(context, D2RL::DataTables::Bank::Rotw, D2RL::DataTables::TableId::TreasureClasses, &treasureClasses);
	if (tableResult != D2RL::DataTables::Result::Success || treasureClasses.revision != expectedRevision || treasureClasses.rowCount == 0) {
		return false;
	}

	D2RL::DataTables::RowView first {
		.structSize = D2RL::DataTables::RowViewSize,
		.bank       = D2RL::DataTables::Bank::Rotw,
	};
	if (dataTables->findRowById(context, D2RL::DataTables::Bank::Rotw, D2RL::DataTables::TableId::TreasureClasses, 0, &first) != D2RL::DataTables::Result::Success) {
		return false;
	}

	char message[192] {};
	std::snprintf(message, sizeof(message), "RotW TreasureClasses has %u compiled runtime rows of %u bytes; ID 0 is row %u.", treasureClasses.rowCount, treasureClasses.rowSize, first.rowIndex);
	context->LogInfo(message);
	return true;
}

static auto ReportOffers(const D2RL::PluginContext* context) noexcept -> bool {
	try {
		D2RL::CustomTables::TableInfo info {
			.structSize = D2RL::CustomTables::TableInfoSize,
		};
		if (customTables->getTableInfo(context, offerTable, D2RL::CustomTables::TableBank::Rotw, &info) != D2RL::CustomTables::Result::Success) {
			return false;
		}

		if (!D2RL::CustomTables::HasTableInfoField(&info, D2RL::CustomTables::TableInfoRequiredSize)) return false;
		if (info.state != D2RL::CustomTables::TableState::Ready) {
			return false;
		}

		if (info.rowSize != sizeof(OfferRow)) {
			return false;
		}
		const uint64_t expectedByteCount = static_cast<uint64_t>(info.rowCount) * sizeof(OfferRow);
		if (info.byteCount != expectedByteCount) {
			return false;
		}

		std::vector<OfferRow> rows(info.rowCount);
		if (customTables->copyRows(context, offerTable, D2RL::CustomTables::TableBank::Rotw, info.revision, rows.data(), info.byteCount) != D2RL::CustomTables::Result::Success) {
			return false;
		}
		char message[160] {};
		if (!rows.empty()) {
			const auto& first = rows.front();
			std::snprintf(message,
				sizeof(message),
				"Custom offers table copied %u row(s); first item is %.4s for %u with adjustment %d.",
				info.rowCount,
				first.itemCode,
				first.price,
				first.adjustment);
		} else {
			std::snprintf(message, sizeof(message), "Custom offers table is ready with no rows.");
		}
		context->LogInfo(message);
		return true;
	} catch (...) {
		return false;
	}
}

static void LogReadFailure(const D2RL::PluginContext* context) noexcept {
	context->LogWarn("The data-tables sample could not read the RotW compiled tables after the load completed.");
}

static void __cdecl OnDataTablesLoaded(const D2RL::PluginContext* context, const D2RL::Lifecycle::DataTablesLoadedEvent* event, void* /*userData*/) noexcept {
	if (context == nullptr) {
		return;
	}

	if (dataTables == nullptr || customTables == nullptr) {
		LogReadFailure(context);
		return;
	}

	if (!D2RL::Lifecycle::HasDataTablesLoadedEventField(event, D2RL::Lifecycle::DataTablesLoadedEventRequiredSize)) {
		LogReadFailure(context);
		return;
	}

	if (!ReportLevels(context, event->revision)) {
		LogReadFailure(context);
		return;
	}

	if (!ReportTreasureClasses(context, event->revision)) {
		LogReadFailure(context);
		return;
	}

	if (!ReportOffers(context)) {
		LogReadFailure(context);
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &DataTablesPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) {
		return false;
	}

	const D2RL::DataTableService* tables          = nullptr;
	const auto                    dataTableResult = context->QueryService(&tables);
	if (dataTableResult != D2RL::ServiceQueryResult::Success || tables == nullptr) {
		return false;
	}
	dataTables = tables;
	if (!D2RL::HasDataTableServiceField(dataTables, D2RL::DataTableServiceRequiredSize)) {
		return false;
	}
	if (!dataTables->getTable || !dataTables->findRowById) return false;

	const D2RL::ResourceService* resources             = nullptr;
	const auto                   resourceServiceResult = context->QueryService(&resources);
	if (resourceServiceResult != D2RL::ServiceQueryResult::Success || !D2RL::HasResourceServiceField(resources, D2RL::ResourceServiceRequiredSize)) {
		return false;
	}
	if (!resources->registerResource) return false;

	const D2RL::CustomTableService* customTableService = nullptr;
	const auto                      customTableResult  = context->QueryService(&customTableService);
	if (customTableResult != D2RL::ServiceQueryResult::Success || !D2RL::HasCustomTableServiceField(customTableService, D2RL::CustomTableServiceRequiredSize)) {
		return false;
	}
	if (!customTableService->registerTable || !customTableService->getTableInfo || !customTableService->copyRows) return false;
	customTables = customTableService;

	const D2RL::Resources::ResourceRegistration resource {
		.structSize = D2RL::Resources::ResourceRegistrationSize,
		.path       = "data/global/excel/d2rloader/data-tables-sample/offers.txt",
		.bytes      = OfferTableText,
		.byteCount  = sizeof(OfferTableText) - 1,
	};
	D2RL::Resources::RegistrationHandle resourceHandle = D2RL::Resources::InvalidHandle;
	if (resources->registerResource(context, &resource, &resourceHandle) != D2RL::Resources::Result::Success) {
		return false;
	}
	const D2RL::CustomTables::TableRegistration table {
		.structSize   = D2RL::CustomTables::TableRegistrationSize,
		.name         = "offers",
		.banks        = D2RL::CustomTables::TableBank::Rotw,
		.rowSize      = sizeof(OfferRow),
		.columns      = OfferColumns.data(),
		.columnCount  = static_cast<uint32_t>(OfferColumns.size()),
		.columnStride = D2RL::CustomTables::ColumnDefinitionSize,
	};
	if (customTables->registerTable(context, &table, &offerTable) != D2RL::CustomTables::Result::Success) {
		return false;
	}

	const D2RL::LifecycleService* lifecycle       = nullptr;
	const auto                    lifecycleResult = context->QueryService(&lifecycle);
	if (lifecycleResult != D2RL::ServiceQueryResult::Success || lifecycle == nullptr) {
		return false;
	}

	if (!D2RL::HasLifecycleServiceField(lifecycle, D2RL::LifecycleServiceRequiredSize)) {
		return false;
	}
	if (!lifecycle->registerDataTablesLoadedListener) return false;

	const D2RL::Lifecycle::DataTablesLoadedListener listener {
		.structSize = D2RL::Lifecycle::DataTablesLoadedListenerSize,
		.flags      = 0,
		.callback   = OnDataTablesLoaded,
		.userData   = nullptr,
	};
	D2RL::Lifecycle::ListenerHandle handle = D2RL::Lifecycle::InvalidHandle;
	return lifecycle->registerDataTablesLoadedListener(context, &listener, &handle) == D2RL::Lifecycle::Result::Success && handle != D2RL::Lifecycle::InvalidHandle;
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
