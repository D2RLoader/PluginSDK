// d2rl_models_p.hlsli
//
// The inputs of the native pixel shader ps_models_p (the forward pass of a character material), for a custom
// pixel shader that D2RLoader loads. This file declares the pixel shader input and output, the constant buffers,
// the textures, and the samplers. It has no lighting code.
//
// Source: permutation 104 of data/hd/shaders/ps_models_p.bin (COLOR_VARIANT=1 and FRESNEL=1, the other options are
// 0), game version 3.1.1.4. The layout was rebuilt from the native shader and tested against it. Another
// permutation can use fewer of these registers. The alpha blend permutations write other outputs: give them the
// native block (see shader_pack.py, --keep).
//
// Rules for a custom shader:
// - Compile it for shader model 5 with fxc: fxc /nologo /T ps_5_0 /E main /O3 /Fo shader.cso shader.hlsl
// - Name the entry point main. It takes PixelInput and returns PixelOutput.
// - Use only the registers declared here. D2RLoader refuses a file when a block uses a register that the native
//   block of the same permutation does not use.
// - Write both outputs. Later passes read output 1. D2RLPackSurface makes it.
// - A name with "Unused" in it is padding. It keeps the offsets of the fields after it. Do not read it.
// - The constant buffers hold values of the game. The offsets can change in a new game version.
//
// Light lists. A pixel reads the list of its screen tile:
// - tileCounts[tile] has the counts: bits 0-5 decals, bits 6-15 point lights, bits 16-23 spot lights, and
//   bits 24-31 point lights with a cube shadow.
// - tileLists[tile].index[n] has the index of a record in records (t8). The order is decals, point lights,
//   spot lights, and then point lights with a cube shadow.
// - A point light uses 3 records: the position relative to the camera, the color (xyz) with the radius (w), and
//   the falloff exponent (x) with the diffuse and specular scale (y, two 16-bit values in one 32-bit value). A spot
//   light and a point light with a cube shadow use 4 records. The game stores integers as float bit patterns.
// - The main light is directionalLights[0]. N.L uses -direction. The color is color * intensity.

#ifndef D2RL_MODELS_P_HLSLI
#define D2RL_MODELS_P_HLSLI

struct PixelInput {
	float4 position     : SV_POSITION;
	float4 unused       : POSITION;
	float3 normal       : NORMAL;
	float4 tangent      : TANGENT;
	float2 uv           : TEXCOORD0;
	float4 cameraOffset : TEXCOORD1; // xyz: surface position minus camera position; w: back-face normal sign
	bool   frontFace    : SV_IsFrontFace;
};

struct PixelOutput {
	float4 color   : SV_Target0; // "Main Color" (R11G11B10_FLOAT), linear HDR after exposure
	float4 surface : SV_Target1; // "Normal/Occlusion/Roughness" (R8G8B8A8_UNORM)
};

cbuffer AmbientConstants : register(b0) {
	float  ambientIntensity;
	float  ambientUseAttenuation;      // > 0: multiply the ambient term by the global attenuation (t44)
	float  ambientDiffuse;
	float  ambientSpecular;
	float4 shCoefficients[9];          // xyz: order-2 spherical harmonics of the irradiance (world space)
};

struct DirectionalLight {
	float3 color;
	uint   lightUnusedW0;
	float  diffuseScale;
	float  specularScale;
	float  intensity;
	uint   shadowSelect;               // 0: shadow map slice 0 and slice 1; 1: slice 1 only; other: no shadow
	float3 direction;                  // from the light; N.L uses -direction
	float  attenuationWeight;          // with drawAttenuationWeight > 0: multiply this light by the global attenuation
};

cbuffer DirectionalLights : register(b1) {
	uint4  directionalLightCount;      // x, at most 3
	DirectionalLight directionalLights[3];
};

struct ColorVariant {
	float4 hsv;                        // x hue shift, y saturation scale, z value scale, w gamma
	float4 bandHue0;                   // xyz: hue shift of hue bands 0-2
	float4 bandHue1;                   // xyz: hue shift of hue bands 3-5
	float4 bandSat0;                   // xyz: saturation scale of hue bands 0-2
	float4 bandSat1;                   // xyz: saturation scale of hue bands 3-5
	float4 tint;                       // xyz tint color, w tint strength
};

cbuffer DrawConstants : register(b2) {
	ColorVariant colorVariants[3];     // [0..17], blended by the RGB channels of the mask texture
	float4 finalCurve;                 // [18] cubic in the value of the final color
	float  finalValueScale;            // [19].x
	float  finalCurveScale;            // [19].y
	float  drawUnused19z;
	uint   finalAdjustEnabled;         // [19].w
	uint   drawFlags;                  // [20].x: 16 = decals, 2 = shadowed point lights and the second light volume
	float  drawAttenuationWeight;      // [20].y
	float  maskMinimum;                // [20].z
	float  drawUnused20w;
	float2 drawUnused21xy;
	float  surfaceOcclusion;           // [21].z, written to output 1 (z)
	uint   fresnelRowMask;             // [21].w: the lowest set bit selects the gradient row
	float  fresnelRampV;               // [22].x
	float2 fresnelScroll;              // [22].yz
	float  fresnelRampScale;           // [22].w
	float  fresnelRowScale;            // [23].x
	float  fresnelColorScale;          // [23].y
	float  fresnelNoiseScaleA;         // [23].z
	float  fresnelNoiseScaleB;         // [23].w
	float2 fresnelUvScale;             // [24].xy
	uint   fresnelMaskChannel;         // [24].z: 0-2 = RGB (linear), 3 = alpha
	float  drawUnused24w;
	float4 drawUnused25[2];            // [25..26]: used by ps_models_outline_p
	uint   fresnelEnabled;             // [27].x
};

cbuffer ViewConstants : register(b3) {
	float2 viewUnused0xy;
	float2 invScreenSize;              // [0].zw
	float2 viewUnused1xy;
	float2 invViewportSize;            // [1].zw
	float2 viewportOrigin;             // [2].xy
	float4 viewUnused3[6];             // [3..8]
	row_major float4x4 cameraToWorld;  // [9..12]: camera-relative position to world position
};

cbuffer MaterialConstants : register(b4) {
	float3 materialThresholds;
	float  emissiveIntensity;
};

cbuffer SpotShadowMatrices : register(b6) {
	row_major float4x4 spotShadowMatrices[4]; // one per slice of t40
};

cbuffer FrameConstants : register(b10) {
	float  exposure;                   // [0].x
	float3 frameUnused0;
	float4 frameUnused1;
	float3 frameUnused2;
	float  time;                       // [2].w
	float4 frameUnused3[10];           // [3..12]
	float  frameUnused13x;
	float  mipBias;                    // [13].y
	int2   tileCount;                  // [13].zw
	row_major float4x4 directionalShadowMatrix; // [14..17], t39 slice 0
	row_major float4x4 secondShadowMatrix;      // [18..21], t39 slice 1 (purpose not known)
	float4 directionalShadowDepth[4];  // [22..25]: [2].z and [3].z give the linear depth
	float4 secondShadowDepth[4];       // [26..29]
	float2 frameUnused30;
	float2 directionalShadowTexel;     // [30].zw
	float3 directionalShadowPcss;      // [31].xyz: light size xy, z scale
	int    directionalShadowMode;      // [31].w: 0 off, 1 one tap, 2 four taps, 3 Poisson 8, 4 PCSS 8, 5 PCSS 16
	float2 frameUnused32;
	float2 secondShadowTexel;          // [32].zw
	float3 secondShadowPcss;           // [33].xyz
	int    secondShadowMode;           // [33].w
	float4 frameUnused34[14];          // [34..47]
	float2 cubeShadowOffset;           // [48].xy
	float2 spotShadowOffset;           // [48].zw
	float  secondShadowStrength;       // [49].x
	float3 frameUnused49;
	float4 frameUnused50[16];          // [50..65]
	float3 frameUnused66;
	float  normalMipBias;              // [66].w
	float4 frameUnused67[18];          // [67..84]
	float3 volumeOrigin;               // [85].xyz
	uint   volumeEnabled;              // [85].w
	float3 volumeSize;                 // [86].xyz
	uint   secondVolumeEnabled;        // [86].w
	float4 frameUnused87;
	float  volumeDiffuseScale;         // [88].x
	float2 frameUnused88;
	float  volumeGamma;                // [88].w
	float3 secondVolumeHalfVector;     // [89].xyz
};

struct TileList {
	uint   index[256];                 // decals, then point lights, then spot lights, then shadowed point lights
};

// Names in quotes are the debug names of the bound resources in a frame capture of the game.
StructuredBuffer<uint>     tileCounts : register(t4); // "Light Bin Index": bits 0-5 decals, 6-15 point, 16-23 spot, 24-31 shadowed point
StructuredBuffer<TileList> tileLists  : register(t5); // "Light Bin Data"
Buffer<float4>             records    : register(t8); // "Light Buffer": decal and light records, see above

Texture2D              AlbedoTexture         : register(t10); // material albedo (sRGB view)
Texture2D              NormalTexture         : register(t11); // X in alpha, Y in green
Texture2D              OrmTexture            : register(t12); // occlusion, roughness, metalness, 1 - emission
Texture2D              MaskTexture           : register(t13); // color variant weights
Texture2D              FresnelGradient       : register(t20); // vfx/textures/fresnel gradient map
Texture2D              FresnelNoiseA         : register(t21); // vfx/textures/fresnel smoke noise
Texture2D              FresnelNoiseB         : register(t22); // vfx/textures/fresnel gaussian noise
Texture2D              FresnelRamp           : register(t23); // vfx/textures/fresnel gradient ramp
Texture2D              FresnelMask           : register(t24); // effect mask
Texture2DArray         DecalAlbedo           : register(t30); // "RGB"
Texture2DArray         DecalNormal           : register(t31); // "NRM"
Texture2DArray         DecalMasks            : register(t32); // "MISC"
TextureCube            PointShadowCube       : register(t33); // "Point Light Cube Shadow Map" (256, R16)
TextureCube            SpecularCube          : register(t34); // data/hd/env/ibl/*.ibls (BC6H, prefiltered mips)
Texture2D              BrdfLut               : register(t37); // data/hd/env/ibl/resources/splitsum.dds
Texture2DArray         ShadowMaps            : register(t39); // "Direction Light Shadow Map" (4096, 2 slices, R16)
Texture2DArray         SpotShadowMaps        : register(t40); // "Spot Light Shadow Map Array" (512, 4 slices)
Texture2D              GlobalAttenuation     : register(t44); // "Global Attenuation Surface" (half resolution, R16F)
Texture3D              VolumeDirection       : register(t45); // 32x8x32 cells, R16G16B16A16F
Texture3D              VolumeColor           : register(t46);
Texture3D              SecondVolumeDirection : register(t47);
Texture3D              SecondVolumeColor     : register(t48);

SamplerState           MaterialSampler       : register(s0);
SamplerState           ClampSampler          : register(s1);
SamplerState           DepthSampler          : register(s3);
SamplerState           VolumeSampler         : register(s4);
SamplerComparisonState ShadowSampler         : register(s6);
SamplerComparisonState CubeShadowSampler     : register(s7);

// Output 1 ("Normal/Occlusion/Roughness"). Later passes read it, so keep this encoding:
// - xy: the world normal as an octahedral vector, times 0.5, plus 0.5. Use the normal before decals change it.
// - z: surfaceOcclusion (b2).
// - w: the roughness of the ORM texture (OrmTexture.y), not changed.
float2 D2RLEncodeNormal(float3 normal) {
	float3 oct = normal / (abs(normal.x) + abs(normal.y) + abs(normal.z));
	return oct.z >= 0 ? oct.xy : (1 - abs(oct.yx)) * (oct.xy >= 0 ? 1 : -1);
}

float4 D2RLPackSurface(float3 normal, float ormRoughness) {
	return float4(D2RLEncodeNormal(normal) * 0.5 + 0.5, surfaceOcclusion, ormRoughness);
}

#endif
