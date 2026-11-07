# Shaders for custom character shaders

These files help you write a custom pixel shader for a model material. D2RLoader
loads the shader when the model loads. The rules, the file names, and the player
options are in the wiki page "Custom character shaders" in the Modders section.

| File | What it is |
| --- | --- |
| `d2rl_models_p.hlsli` | The inputs of the native pixel shader `ps_models_p`: constant buffers, textures, samplers, and the input and output of the shader. It has no lighting code. |
| `examples/flat_p104.hlsl` | A small shader for permutation 104. It draws the albedo texture with no lighting. |
| `../tools/shader_pack.py` | Packs compiled shaders into a shader file (`ps_<name>.bin`) that D2RLoader accepts. |

Quick start. Copy the native `ps_models_p.bin` into this folder, and run the commands here:

```text
fxc /nologo /T ps_5_0 /E main /O3 /Fo flat_p104.cso examples/flat_p104.hlsl
python ../tools/shader_pack.py pack ps_models_p.bin ps_my_flat.bin --block 104=flat_p104.cso --keep 130
```

Put `ps_my_flat.bin` in `data/hd/shaders/` of a model package or a mod. Give the
material the key `D2RLPixelShader = "my_flat"`.

The layout of the inputs belongs to one game version. A new game version can change it.
