// From examples/dropdown/dropdown_sample_plugin.cpp.
// Widgets is the WidgetService pointer. label is a handle from findWidget.
static auto ShowSelection(const D2RL::PluginContext* context, WidgetHandle label) noexcept -> WidgetResult {
	char text[32] {};
	std::snprintf(text, sizeof(text), "Selected index: %u", SelectedIndex);
	return Widgets->setText(context, label, text);
}
