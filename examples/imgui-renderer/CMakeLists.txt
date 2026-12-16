set(imgui "${D2RLPLUGIN_IMGUI_SOURCE_DIR}")
if(NOT EXISTS "${imgui}/examples/imgui_impl_dx12.cpp")
	message(FATAL_ERROR "D2RLPLUGIN_IMGUI_SOURCE_DIR must point to Dear ImGui 1.77 with examples/imgui_impl_dx12.cpp.")
endif()

d2rlplugin_add_sample(D2RLImguiRendererSamplePlugin "d2rl-imgui-renderer-sample"
	imgui_renderer_sample_plugin.cpp
	imgui_renderer_sample_plugin.rc
	"${imgui}/imgui.cpp"
	"${imgui}/imgui_draw.cpp"
	"${imgui}/imgui_widgets.cpp"
	"${imgui}/examples/imgui_impl_dx12.cpp"
)
set_target_properties(D2RLImguiRendererSamplePlugin PROPERTIES
	EXCLUDE_FROM_ALL TRUE
	ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}"
	ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}"
)
target_include_directories(D2RLImguiRendererSamplePlugin SYSTEM PRIVATE "${imgui}" "${imgui}/examples")
target_compile_definitions(D2RLImguiRendererSamplePlugin PRIVATE
	IMGUI_DISABLE_WIN32_DEFAULT_CLIPBOARD_FUNCTIONS
	IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS
	IMGUI_USE_WCHAR32
	NOMINMAX
	WIN32_LEAN_AND_MEAN
)
if(D2RLPLUGIN_IMGUI_SAMPLE_CHECK)
	target_compile_definitions(D2RLImguiRendererSamplePlugin PRIVATE $<$<CONFIG:Debug>:D2RLPLUGIN_IMGUI_SAMPLE_CHECK>)
endif()
target_link_libraries(D2RLImguiRendererSamplePlugin PRIVATE d3d12 d3dcompiler)
