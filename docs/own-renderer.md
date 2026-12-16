# Draw with your own renderer

Use `GraphicsService` when your client plugin needs to record its own
Direct3D 12 draw commands. This guide connects Dear ImGui to the game without
hooks on presentation, resizing, queue submission, or swap chain creation.
It uses `InputService` instead of a Win32 platform backend. Do not replace
the game window procedure.

D2RLoader loads the Direct3D 12 library that the game uses before the plugins,
so a plugin imports `d3d12.dll` in the normal way and does not ship its own
`d3d12.dll`.

## Build the example

The [sample plugin](../examples/imgui-renderer/imgui_renderer_sample_plugin.cpp)
builds its own Dear ImGui context and DX12 backend into its DLL. Dear ImGui's
binary layout can change between versions. Do not share a context, font atlas,
or draw data with D2RLoader or another plugin.

From the SDK root, in the x64 Visual Studio developer environment:

```powershell
$imgui = 'D:/path/to/D2RLoader/build/obj/debug/_deps/overlay_imgui-src'
cmake -S . -B build/imgui-sample -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DD2RLPLUGIN_IMGUI_SOURCE_DIR=$imgui"
cmake --build build/imgui-sample --target D2RLImguiRendererSamplePlugin
```

Use the Dear ImGui 1.77 source that D2RLoader fetches for its overlay tests.
The sample uses the DX12 backend in that version's `examples` directory.
CMake does not fetch Dear ImGui, and the default build does not build this
target. The output DLL is
`build/imgui-sample/bin/debug/d2rloader/plugins/d2rl-imgui-renderer-sample.dll`.

With the plugin loaded in a graphical client, press **Count click** and check
that the count increases by one. Click **Text** and type a few characters.
Press Enter or click away to end editing. This sample supports basic text entry
and edit keys. It does not implement clipboard shortcuts, controller navigation,
or an in-overlay preview of input method composition.

## Set up the renderer

1. Query `GraphicsService` and `InputService` during plugin load. Check the
   version and size of each table before you use its fields.
2. During load, register a device listener and a render listener for
   `Overlay::Phase::AfterGameUi`. Create the ImGui context before you return
   from load and make it current when you use it.
   If the device already exists, `DeviceReady` arrives before the first render
   callback. The graphics render listener does not support earlier phases.
3. In `DeviceReady`, create your own shader-visible descriptor heap. Give the
   DX12 backend the device, target format, and number of back buffers from
   `DeviceEvent::info`. The sample uses one shader resource descriptor for the
   font atlas. This version of the backend uploads that atlas once on a temporary
   queue that it creates and owns. It does not submit the game's command list.

The device and queue are borrowed. Do not release the game's references. The
sample owns only the resources it creates, such as the heap and backend buffers.

## Record each frame

Use `RenderFrame::width` and `height` for the size of the bound target. The
sample gives Dear ImGui 1.77 target pixels and converts pointer coordinates
from client pixels by multiplying by `targetSize / clientSize` on each axis.
Use the inverse conversion for results you send back to `InputService`, such as
the text cursor position. `getGameWindowInfo` supplies the client size, focus,
and minimized state. `OverlayService::getViewInfo` also reports the client size,
the size of the rendered game picture, and the picture rectangle in client
pixels. Use that rectangle to align with the world. The `AfterGameUi` target
covers the entire back buffer, not just the game picture.

Feed input, call the DX12 backend's `NewFrame`, then call `ImGui::NewFrame`.
Build the ImGui controls, call `ImGui::Render`, bind your descriptor heap, and
pass `ImGui::GetDrawData()` and `RenderFrame::commandList` to the DX12 backend.
The render target is already bound in `D3D12_RESOURCE_STATE_RENDER_TARGET`.
Leave it in that state. You may set your pipeline, heaps, viewport, and scissor.
D2RLoader sets the state it needs for the next draw.

The command list, target, and target view belong to D2RLoader. Use them only
during this call. Do not close, reset, or execute the command list. Do not call
Present. The backend uses a ring of vertex and index buffers. Record once per
frame and keep resources alive while recorded commands can still use them.

## Handle resizing and unload

`DeviceEvent::flags` includes `Graphics::DeviceEventFlags::GpuIdle` when
D2RLoader has confirmed that the GPU no longer uses the plugin's recorded
commands, or the device has been removed. Use this flag to decide when it is
safe to release or replace your GPU objects.

- `BeforeResize`: stop recording and release any references to the old back
  buffers, even if `GpuIdle` is clear. The sample keeps no back buffer or view
  between callbacks. It keeps its own backend objects at this step.
- `AfterResize`: a size change alone needs no backend rebuild. Use the new
  dimensions from the next frame. If the target format or back buffer count
  changed, rebuild only when `GpuIdle` is set. If the flag is clear, stop
  drawing, log once, and keep the old objects alive until a later notice with
  `GpuIdle`.
- `DeviceClosing`: this notice always has `GpuIdle`. Shut down the DX12 backend
  and release the owned heap directly in the callback. Keep the device listener
  registered for this notice during teardown and plugin unload.
- `D2RLoaderUnloadPlugin`: destroy the plugin's ImGui context only if no GPU
  objects remain. If D2RLoader cannot prove GPU completion during teardown,
  it skips `DeviceClosing` and keeps the DLL loaded until process exit. Leave
  the backend, heap, and context alive in that case. Do not release them from
  a DLL detach handler or static destructor. The loader closes the plugin's
  text session and removes its listeners. Do not call UI-thread functions from
  the unload export.

Device notices can run outside the UI thread. D2RLoader serializes the device
and render callbacks of a plugin. The sample keeps input data on the UI thread
and does not call ImGui from the input or window listeners. Callback
serialization only covers CPU execution. Use the notice flag for GPU lifetime.
Do not wait or signal the game's queue to reclaim resources.

## Connect pointer and text input

- Register a `First` input listener for pointer moves, buttons, and wheel.
  Consume a button press only when the overlay owns it. The SDK routes the
  matching release, drag, or `Cancel` to that listener. Forward the other
  events to the game. The sample tests the click against the last drawn window
  bounds and keeps press and release edges in order for ImGui 1.77.
- Use a window listener to clear active input when the game loses focus or is
  minimized. Do not read or change the window procedure. The `HWND` from
  `getGameWindowInfo` is for owning or positioning a separate plugin window.
- Open a text session with `beginTextSession` on the UI thread when an ImGui
  text field becomes active. Only one plugin can hold a session at a time.
  If a game text box or another plugin has it, let that owner keep the keys.
  During your session, the SDK does not send the keyboard events to your
  raw input listener. Send `Character` code points to ImGui and translate
  `EditKey` events into the version's key input API.
- `CompositionEnd` text is also sent as `Character` events. Do not insert it
  twice. If you show a composition preview, copy the event's UTF-8 text before
  the callback returns. Use `setTextSessionRect` to give the SDK the ImGui
  caret position in client pixels. Use `getClipboardText` and `setClipboardText`
  if your editor implements clipboard commands.
- Call `endTextSession` on the UI thread when editing stops. If the SDK sends
  `Ended`, clear the session handle and cancel editing. Do not reuse that handle.

## Check pointer and text input

For a Debug game check, configure with `-DD2RLPLUGIN_IMGUI_SAMPLE_CHECK=ON`.
The DLL then exports `D2RLoaderImguiSampleReadCheck`, with the signature and
output in [imgui_sample_check.h](../examples/imgui-renderer/imgui_sample_check.h).
Call the export on the SDK UI thread with `structSize = sizeof(ImguiSampleCheck)`.
This is a private test interface. Normal and Release builds do not export it.

1. Wait for the widget coordinates in the snapshot. Capture a final frame
   that shows the window to check the drawing separately from the input.
2. Move to `buttonX, buttonY` and send a left press and release through the
   game's input path. Wait for `clickCount` to increase by one.
3. Click `textX, textY`. Wait for `textSessionActive`, then send text through
   the game's text input path. Wait for `text` to equal the exact UTF-8 input.
4. Press Enter or click outside the text field. Check that the session closes
   and the entered text remains. Compare `frameNumber` between snapshots to
   check that rendering advanced.
