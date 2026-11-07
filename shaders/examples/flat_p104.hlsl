// A small custom pixel shader for permutation 104 of ps_models_p.bin: the forward pass of a VariantMaterial with
// the options FRESNEL=1, and all other options 0. It draws the albedo texture with no lighting.
//
// Use it to test the tool chain. Build:
//   fxc /nologo /T ps_5_0 /E main /O3 /Fo flat_p104.cso flat_p104.hlsl
//   python ../../tools/shader_pack.py pack ps_models_p.bin ps_my_flat.bin --block 104=flat_p104.cso --keep 130
//
// It reads only b2, b10, t10, t12, and s0. The native shader uses all of them in this permutation, so the file
// passes the register check of D2RLoader.

#include "../d2rl_models_p.hlsli"

// The color target holds values that the exposure already scaled. 1.0 shows a texel at its texture color before
// the tone mapping. A value above about 0.9 can make light textures glow through the bloom.
static const float Brightness = 0.8;

PixelOutput main(PixelInput input) {
	float3 albedo = AlbedoTexture.SampleBias(MaterialSampler, input.uv, mipBias).xyz;
	float4 orm    = OrmTexture.SampleBias(MaterialSampler, input.uv, mipBias);
	float  side   = input.frontFace ? 1 : -input.cameraOffset.w; // the native shader flips the normal on a back face
	float3 normal = normalize(side * input.normal);

	PixelOutput output;
	output.color   = float4(albedo * Brightness, 1);
	output.surface = D2RLPackSurface(normal, orm.y);
	return output;
}
