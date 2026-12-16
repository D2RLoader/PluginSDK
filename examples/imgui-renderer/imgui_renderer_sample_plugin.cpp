#include <D2RLPlugin/api.h>
#include <cfloat>
#include <chrono>
#include <d3d12.h>
#include <deque>
#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <limits>
#include <windows.h>

#ifdef D2RLPLUGIN_IMGUI_SAMPLE_CHECK
	#include "imgui_sample_check.h"

	#include <cstring>
#endif

static_assert(IMGUI_VERSION_NUM == 17'700, "Use Dear ImGui 1.77 for this sample.");

namespace Graphics = D2RL::Graphics;
namespace Input    = D2RL::Input;
using Clock        = std::chrono::steady_clock;

static constexpr D2RL::PluginInfo PluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "imgui-renderer-sample",
	.name        = "Dear ImGui Renderer Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Draws a Dear ImGui window after the game UI.",
	.flags       = D2RL::PluginFlags::Client,
};

struct CurrentContext {
	ImGuiContext* previous = ImGui::GetCurrentContext();

	explicit CurrentContext(ImGuiContext* context) { ImGui::SetCurrentContext(context); }

	~CurrentContext() { ImGui::SetCurrentContext(previous); }
};

struct Renderer {
	ImGuiContext*         imgui         = nullptr;
	const ID3D12Device*   device        = nullptr;
	// Release explicitly. If DeviceClosing is skipped, the heap stays alive until process exit.
	ID3D12DescriptorHeap* heap          = nullptr;
	uint32_t              format        = 0;
	uint32_t              bufferCount   = 0;
	bool                  initialized   = false;
	bool                  resizing      = false;
	bool                  waitingForGpu = false;
};

struct ClientRect {
	ImVec2 min;
	ImVec2 max;

	auto Contains(ImVec2 point) const -> bool {
		if (point.x < min.x || point.y < min.y) return false;
		return point.x < max.x && point.y < max.y;
	}
};

struct PointerEdge {
	ImVec2 position;
	bool   down;
};

struct TextInput {
	Input::TextEventKind kind;
	uint32_t             codePoint;
	uint32_t             virtualKey;
	uint32_t             modifiers;
};

struct UiState {
	std::deque<PointerEdge>  pointerEdges;
	std::deque<TextInput>    textEvents;
	Input::TextSessionHandle session = Input::InvalidTextSessionHandle;
	ClientRect               windowBounds {};
	ImVec2                   pointer { -FLT_MAX, -FLT_MAX };
	ImVec2                   caret {};
	float                    wheel       = 0.0F;
	uint32_t                 lastEditKey = 0;
	uint32_t                 clickCount  = 0;
	char                     text[128] {};
	bool                     resetFocus = false;
	bool                     caretValid = false;
	Clock::time_point        lastFrame {};
};

static Renderer                  renderer;
static UiState                   ui;
static const D2RL::InputService* input = nullptr;

#ifdef D2RLPLUGIN_IMGUI_SAMPLE_CHECK
static ImguiSampleCheck checkSnapshot { .structSize = sizeof(ImguiSampleCheck) };

static void SetCheckPoint(const ImVec2& clientScale, int32_t& x, int32_t& y) {
	const auto min  = ImGui::GetItemRectMin();
	const auto size = ImGui::GetItemRectSize();
	x               = static_cast<int32_t>((min.x + size.x * 0.25F) * clientScale.x);
	y               = static_cast<int32_t>((min.y + size.y * 0.5F) * clientScale.y);
}

D2RL_PLUGIN_EXPORT auto __cdecl D2RLoaderImguiSampleReadCheck(ImguiSampleCheck* check) noexcept -> bool {
	if (check == nullptr || check->structSize != sizeof(ImguiSampleCheck)) return false;
	*check = checkSnapshot;
	return true;
}
#endif

static void SetCaret(int x, int y) {
	ui.caret      = { static_cast<float>(x), static_cast<float>(y) };
	ui.caretValid = true;
}

static void ConfigureImGui() {
	auto& io                       = ImGui::GetIO();
	io.IniFilename                 = nullptr;
	io.LogFilename                 = nullptr;
	io.ImeSetInputScreenPosFn      = SetCaret;
	io.GetClipboardTextFn          = nullptr;
	io.SetClipboardTextFn          = nullptr;
	io.KeyMap[ImGuiKey_Tab]        = VK_TAB;
	io.KeyMap[ImGuiKey_LeftArrow]  = VK_LEFT;
	io.KeyMap[ImGuiKey_RightArrow] = VK_RIGHT;
	io.KeyMap[ImGuiKey_UpArrow]    = VK_UP;
	io.KeyMap[ImGuiKey_DownArrow]  = VK_DOWN;
	io.KeyMap[ImGuiKey_Home]       = VK_HOME;
	io.KeyMap[ImGuiKey_End]        = VK_END;
	io.KeyMap[ImGuiKey_Delete]     = VK_DELETE;
	io.KeyMap[ImGuiKey_Backspace]  = VK_BACK;
	io.KeyMap[ImGuiKey_Enter]      = VK_RETURN;
	io.KeyMap[ImGuiKey_Escape]     = VK_ESCAPE;
}

static void ShutdownRenderer() {
	if (renderer.initialized) ImGui_ImplDX12_Shutdown();
	renderer.initialized = false;
	renderer.device      = nullptr;
	if (renderer.heap != nullptr) renderer.heap->Release();
	renderer.heap = nullptr;
}

static auto InitRenderer(const Graphics::DeviceInfo& info) -> bool {
	if (info.device == nullptr || info.format == DXGI_FORMAT_UNKNOWN) return false;
	constexpr auto MaxBufferCount = static_cast<uint32_t>(std::numeric_limits<int>::max());
	if (info.backBufferCount == 0 || info.backBufferCount > MaxBufferCount) return false;

	const D3D12_DESCRIPTOR_HEAP_DESC description {
		.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
		.NumDescriptors = 1,
		.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
	};
	const auto result = info.device->CreateDescriptorHeap(&description, IID_PPV_ARGS(&renderer.heap));
	if (FAILED(result)) return false;

	const auto format      = static_cast<DXGI_FORMAT>(info.format);
	const auto bufferCount = static_cast<int>(info.backBufferCount);
	const auto cpu         = renderer.heap->GetCPUDescriptorHandleForHeapStart();
	const auto gpu         = renderer.heap->GetGPUDescriptorHandleForHeapStart();
	renderer.initialized   = ImGui_ImplDX12_Init(info.device, bufferCount, format, renderer.heap, cpu, gpu);
	if (!renderer.initialized) return false;
	if (!ImGui_ImplDX12_CreateDeviceObjects()) return false;

	renderer.device      = info.device;
	renderer.format      = info.format;
	renderer.bufferCount = info.backBufferCount;
	return true;
}

static auto MatchesRenderer(const Graphics::DeviceInfo& info) -> bool {
	if (renderer.device != info.device) return false;
	return renderer.format == info.format && renderer.bufferCount == info.backBufferCount;
}

static void RefreshRenderer(const D2RL::PluginContext* context, const Graphics::DeviceEvent& event) {
	if (renderer.initialized) {
		const bool matches = MatchesRenderer(event.info);
		if (matches && !renderer.waitingForGpu) return;

		const bool gpuIdle = (event.flags & static_cast<uint32_t>(Graphics::DeviceEventFlags::GpuIdle)) != 0;
		if (!gpuIdle) {
			if (!renderer.waitingForGpu) context->LogWarn("The Dear ImGui sample paused drawing. GPU completion is not confirmed for its previous renderer.");
			renderer.waitingForGpu = true;
			return;
		}

		renderer.waitingForGpu = false;
		if (matches) return;
		ShutdownRenderer();
	}

	if (InitRenderer(event.info)) return;
	ShutdownRenderer();
	context->LogError("The Dear ImGui sample could not create its Direct3D 12 renderer.");
}

static void __cdecl OnDevice(const D2RL::PluginContext* context, const Graphics::DeviceEvent* event, void*) noexcept {
	if (event == nullptr || event->structSize < Graphics::DeviceEventSize) return;

	const CurrentContext current(renderer.imgui);
	switch (event->change) {
		case Graphics::DeviceChange::BeforeResize:
			renderer.resizing = true;
			// No back buffer or target view survives the render callback.
			return;
		case Graphics::DeviceChange::DeviceClosing:
			ShutdownRenderer();
			renderer.resizing      = false;
			renderer.waitingForGpu = false;
			return;
		case Graphics::DeviceChange::DeviceReady:
		case Graphics::DeviceChange::AfterResize:
			renderer.resizing = false;
			RefreshRenderer(context, *event);
			return;
	}
}

static auto __cdecl OnPointer(const D2RL::PluginContext*, Input::InputEvent* event, void*) noexcept -> Input::InputEventResult {
	if (event == nullptr || event->structSize < Input::InputEventSize) return Input::InputEventResult::Native;
	if (event->kind == Input::InputEventKind::Cancel) {
		ui.pointerEdges.clear();
		ui.resetFocus = true;
		return Input::InputEventResult::Native;
	}

	ui.pointer        = { static_cast<float>(event->pointerX), static_cast<float>(event->pointerY) };
	const bool inside = ui.windowBounds.Contains(ui.pointer);
	if (event->kind == Input::InputEventKind::Wheel && inside) {
		ui.wheel += static_cast<float>(event->wheelSteps);
		return Input::InputEventResult::Consume;
	}

	if (event->code != static_cast<uint32_t>(Input::MouseButton::Left)) return Input::InputEventResult::Native;
	if (event->kind == Input::InputEventKind::Down) {
		ui.pointerEdges.push_back({ ui.pointer, true });
		return inside ? Input::InputEventResult::Consume : Input::InputEventResult::Native;
	}

	if (event->kind == Input::InputEventKind::Up) ui.pointerEdges.push_back({ ui.pointer, false });
	return Input::InputEventResult::Native;
}

static void __cdecl OnWindow(const D2RL::PluginContext*, const Input::WindowEvent* event, void*) noexcept {
	if (event == nullptr || event->structSize < Input::WindowEventSize) return;
	constexpr auto reset = static_cast<uint32_t>(Input::WindowChange::FocusLost) | static_cast<uint32_t>(Input::WindowChange::Minimized);
	if ((event->changes & reset) == 0) return;

	ui.pointerEdges.clear();
	ui.resetFocus   = true;
	ui.windowBounds = {};
}

static void __cdecl OnText(const D2RL::PluginContext*, const Input::TextEvent* event, void*) noexcept {
	if (event == nullptr || event->structSize < Input::TextEventSize) return;
	if (event->kind == Input::TextEventKind::Ended) {
		ui.session = Input::InvalidTextSessionHandle;
		ui.textEvents.clear();
		ui.resetFocus = true;
		return;
	}

	if (event->kind == Input::TextEventKind::Character || event->kind == Input::TextEventKind::EditKey) {
		ui.textEvents.push_back({ .kind = event->kind, .codePoint = event->codePoint, .virtualKey = event->virtualKey, .modifiers = event->modifiers });
	}
}

static void FeedText(ImGuiIO& io) {
	io.KeysDown[ui.lastEditKey] = false;
	io.KeyCtrl                  = false;
	io.KeyShift                 = false;
	const auto previousKey      = ui.lastEditKey;
	ui.lastEditKey              = 0;
	while (!ui.textEvents.empty()) {
		const auto& event = ui.textEvents.front();
		if (event.kind == Input::TextEventKind::Character) {
			io.AddInputCharacter(event.codePoint);
			ui.textEvents.pop_front();
			continue;
		}

		// Version 1.77 needs a frame with the key up between two presses of the same key.
		if (event.virtualKey == previousKey && previousKey != 0) return;
		if (event.virtualKey != 0 && event.virtualKey < IM_ARRAYSIZE(io.KeysDown)) {
			constexpr auto ctrl         = static_cast<uint32_t>(Input::ModifierState::LeftControl) | static_cast<uint32_t>(Input::ModifierState::RightControl);
			constexpr auto shift        = static_cast<uint32_t>(Input::ModifierState::LeftShift) | static_cast<uint32_t>(Input::ModifierState::RightShift);
			ui.lastEditKey              = event.virtualKey;
			io.KeysDown[ui.lastEditKey] = true;
			io.KeyCtrl                  = (event.modifiers & ctrl) != 0;
			io.KeyShift                 = (event.modifiers & shift) != 0;
		}
		ui.textEvents.pop_front();
		return;
	}
}

static void FeedPointer(ImGuiIO& io, const ImVec2& clientScale) {
	auto position = ui.pointer;
	if (!ui.pointerEdges.empty()) {
		// Keep both edges when a full click arrives between two frames.
		const auto edge = ui.pointerEdges.front();
		ui.pointerEdges.pop_front();
		io.MouseDown[0] = edge.down;
		position        = edge.position;
	}
	if (position.x != -FLT_MAX) io.MousePos = { position.x / clientScale.x, position.y / clientScale.y };
	io.MouseWheel += ui.wheel;
	ui.wheel       = 0.0F;
}

static void ResetInput(ImGuiIO& io) {
	ImGui::SetWindowFocus(nullptr);
	io.MouseDown[0] = false;
	io.MousePos     = { -FLT_MAX, -FLT_MAX };
	ui.resetFocus   = false;
	ui.wheel        = 0.0F;
	ui.textEvents.clear();
}

static void UpdateTextSession(const D2RL::PluginContext* context, bool active) {
	if (!active) {
		if (ui.session != Input::InvalidTextSessionHandle) input->endTextSession(context, ui.session);
		ui.session = Input::InvalidTextSessionHandle;
		ui.textEvents.clear();
		return;
	}

	if (ui.session == Input::InvalidTextSessionHandle) {
		const Input::TextSessionRegistration registration { .structSize = Input::TextSessionRegistrationSize, .callback = OnText };
		input->beginTextSession(context, &registration, &ui.session);
	}
}

static void BuildWindow(const D2RL::PluginContext* context, const ImVec2& clientScale, bool focused) {
	ImGui::SetNextWindowPos({ 32.0F, 64.0F });
	ImGui::SetNextWindowSize({ 320.0F, 152.0F });
	constexpr auto flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
	ImGui::Begin("Dear ImGui Renderer Sample", nullptr, flags);
	const auto   pos  = ImGui::GetWindowPos();
	const auto   size = ImGui::GetWindowSize();
	const ImVec2 min { pos.x * clientScale.x, pos.y * clientScale.y };
	const ImVec2 max { (pos.x + size.x) * clientScale.x, (pos.y + size.y) * clientScale.y };
	ui.windowBounds = focused ? ClientRect { min, max } : ClientRect {};

	if (ImGui::Button("Count click")) ++ui.clickCount;
#ifdef D2RLPLUGIN_IMGUI_SAMPLE_CHECK
	SetCheckPoint(clientScale, checkSnapshot.buttonX, checkSnapshot.buttonY);
#endif
	ImGui::SameLine();
	ImGui::Text("Clicks: %u", ui.clickCount);
	ImGui::InputText("Text", ui.text, sizeof(ui.text));
	const bool editing = ImGui::IsItemActive();
#ifdef D2RLPLUGIN_IMGUI_SAMPLE_CHECK
	SetCheckPoint(clientScale, checkSnapshot.textX, checkSnapshot.textY);
#endif
	ImGui::End();
	UpdateTextSession(context, focused && editing);
}

static void __cdecl OnRender(const D2RL::PluginContext* context, const Graphics::RenderFrame* frame, void*) noexcept {
	if (frame == nullptr || frame->structSize < Graphics::RenderFrameSize) return;
	if (!renderer.initialized || renderer.resizing || renderer.waitingForGpu) {
		ui.windowBounds = {};
		ui.pointerEdges.clear();
		ui.resetFocus = true;
		UpdateTextSession(context, false);
		return;
	}
	if (frame->commandList == nullptr || frame->format != renderer.format) return;
	if (frame->width == 0 || frame->height == 0) return;

	Input::GameWindowInfo window { .structSize = Input::GameWindowInfoSize };
	if (input->getGameWindowInfo(context, &window) != Input::Result::Success) return;
	if (window.clientWidth <= 0 || window.clientHeight <= 0) return;
	if ((window.flags & static_cast<uint32_t>(Input::GameWindowFlags::Minimized)) != 0) return;

	const CurrentContext current(renderer.imgui);
	auto&                io = ImGui::GetIO();
	io.DisplaySize          = { static_cast<float>(frame->width), static_cast<float>(frame->height) };
	const ImVec2 clientScale { static_cast<float>(window.clientWidth) / io.DisplaySize.x, static_cast<float>(window.clientHeight) / io.DisplaySize.y };
	const auto   now = Clock::now();
	io.DeltaTime     = ui.lastFrame < now && ui.lastFrame != Clock::time_point {} ? std::chrono::duration<float>(now - ui.lastFrame).count() : 1.0F / 60.0F;
	ui.lastFrame     = now;

	const bool focused = (window.flags & static_cast<uint32_t>(Input::GameWindowFlags::Focused)) != 0;
	if (ui.resetFocus || !focused)
		ResetInput(io);
	else
		FeedPointer(io, clientScale);
	FeedText(io);
	ImGui_ImplDX12_NewFrame();
	ImGui::NewFrame();
	BuildWindow(context, clientScale, focused);
	ImGui::Render();

	if (ui.session != Input::InvalidTextSessionHandle && ui.caretValid) {
		const Input::WindowRect rect { static_cast<int32_t>(ui.caret.x * clientScale.x), static_cast<int32_t>(ui.caret.y * clientScale.y), 1, 1 };
		input->setTextSessionRect(context, ui.session, &rect);
	}

	ID3D12DescriptorHeap* const heaps[] { renderer.heap };
	frame->commandList->SetDescriptorHeaps(1, heaps);
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), frame->commandList);

#ifdef D2RLPLUGIN_IMGUI_SAMPLE_CHECK
	checkSnapshot.frameNumber       = frame->frameNumber;
	checkSnapshot.clickCount        = ui.clickCount;
	checkSnapshot.textSessionActive = ui.session != Input::InvalidTextSessionHandle;
	std::memcpy(checkSnapshot.text, ui.text, sizeof(ui.text));
#endif
}

static auto RegisterListeners(const D2RL::PluginContext* context, const D2RL::GraphicsService& graphics) -> bool {
	Graphics::ListenerHandle                   deviceHandle {};
	Graphics::ListenerHandle                   renderHandle {};
	Input::ListenerHandle                      pointerHandle {};
	Input::ListenerHandle                      windowHandle {};
	const Graphics::DeviceListenerRegistration device { .structSize = Graphics::DeviceListenerRegistrationSize, .callback = OnDevice };
	const Graphics::RenderListenerRegistration render { .structSize = Graphics::RenderListenerRegistrationSize, .phase = D2RL::Overlay::Phase::AfterGameUi, .callback = OnRender };
	constexpr auto                             mouseEvents
	    = static_cast<uint32_t>(Input::InputEventMask::MouseMove) | static_cast<uint32_t>(Input::InputEventMask::MouseButton) | static_cast<uint32_t>(Input::InputEventMask::Wheel);
	const Input::InputListenerRegistration pointer {
		.structSize = Input::InputListenerRegistrationSize,
		.stage      = Input::InputStage::First,
		.devices    = static_cast<uint32_t>(Input::InputDeviceMask::Mouse),
		.events     = mouseEvents,
		.callback   = OnPointer,
	};
	const Input::WindowListenerRegistration window { .structSize = Input::WindowListenerRegistrationSize, .callback = OnWindow };

	if (graphics.registerDeviceListener(context, &device, &deviceHandle) != Graphics::Result::Success) return false;
	if (graphics.registerRenderListener(context, &render, &renderHandle) != Graphics::Result::Success) return false;
	if (input->registerInputListener(context, &pointer, &pointerHandle) != Input::Result::Success) return false;
	return input->registerWindowListener(context, &window, &windowHandle) == Input::Result::Success;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &PluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) return false;

	const D2RL::GraphicsService* graphics = nullptr;
	if (context->QueryService(&graphics) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasGraphicsServiceField(graphics, D2RL::GraphicsServiceRegisterRenderListenerFieldEnd)) return false;
	if (context->QueryService(&input) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasInputServiceField(input, D2RL::InputServiceRegisterWindowListenerFieldEnd)) return false;
	if (!RegisterListeners(context, *graphics)) return false;

	IMGUI_CHECKVERSION();
	const CurrentContext previous(ImGui::GetCurrentContext());
	renderer.imgui = ImGui::CreateContext();
	ImGui::SetCurrentContext(renderer.imgui);
	ConfigureImGui();
	ImGui::StyleColorsDark();
	return true;
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {
	// If D2RLoader skipped DeviceClosing, it keeps this DLL loaded. Keep the backend and its context alive.
	if (renderer.heap != nullptr) return;
	if (renderer.imgui == nullptr) return;

	ImGui::DestroyContext(renderer.imgui);
	renderer.imgui = nullptr;
}
