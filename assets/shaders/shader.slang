struct VsInput{
	float2 inPosition;
	float3 inColor;
};

struct UniformBuffer{
	float4x4 model;
	float4x4 view;
	float4x4 projection;
};

ConstantBuffer<UniformBuffer> ubo; 

struct ControlPoint{
	float3 inPosition;
	float3 inColor;
};

struct OverlayConstants{
// uses 112 bytes of 128 bytes available in push constant range
	float4 worldXInCameraSpace;
	float4 worldYInCameraSpace;
	float4 worldZInCameraSpace;
	float2 framebufferSize;
};

[[vk::push_constant]] ConstantBuffer<OverlayConstants> overlay;

struct VSOutput{
	float3 color;
	float4 pos : SV_Position;
};

[shader("vertex")]
ControlPoint vertMain(VsInput input) {
	ControlPoint point;
	// Convert postions to world space.
	point.inPosition = mul(ubo.model, float4(input.inPosition, 0.0, 1.0)).xyz;
	point.inColor = input.inColor;
	return point;
}

struct TessFactors {
    float outer[4] : SV_TessFactor;
    float inner[2] : SV_InsideTessFactor;
};

TessFactors constants(InputPatch<ControlPoint, 4> patch) {
	TessFactors factors;
	// Set the tessellation factors for the outer edges and inner area of the patch.
	factors.outer[0] = 256.0f; // Edge 0
	factors.outer[1] = 256.0f; // Edge 1
	factors.outer[2] = 256.0f; // Edge 2
	factors.outer[3] = 256.0f; // Edge 3
	factors.inner[0] = 256.0f; // Inner factor 0
	factors.inner[1] = 256.0f; // Inner factor 1
	return factors;
}

[domain("quad")]
[partitioning("integer")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(4)]
[patchconstantfunc("constants")]
[shader("hull")]
ControlPoint hullMain(InputPatch<ControlPoint, 4> patch, uint id : SV_OutPutControlPointID) {
	return patch[id];
}

float terrainGradientDot(int2 cell, float2 offset) {
	// Hash the grid corner to select one of eight unit gradients.
	uint hash = (asuint(cell.x) * 0x9e3779b9u) ^ (asuint(cell.y) * 0x85ebca6bu);
	hash ^= hash >> 16;
	hash *= 0x7feb352du;
	hash ^= hash >> 15;
	hash *= 0x846ca68bu;
	hash ^= hash >> 16;

	float x = (hash & 1u) != 0u ? -offset.x : offset.x;
	float y = (hash & 2u) != 0u ? -offset.y : offset.y;
	if ((hash & 4u) != 0u) {
		return (x + y) * 0.70710678f;
	}
	return (hash & 8u) != 0u ? x : y;
}

float terrainNoise(float2 position) {
	int2 cell = int2(floor(position));
	float2 local = position - float2(cell);
	// Quintic weights keep the slope continuous across grid boundaries.
	float2 blend = local * local * local * (local * (local * 6.0f - 15.0f) + 10.0f);

	float bottomLeft = terrainGradientDot(cell, local);
	float bottomRight = terrainGradientDot(cell + int2(1, 0), local - float2(1, 0));
	float topLeft = terrainGradientDot(cell + int2(0, 1), local - float2(0, 1));
	float topRight = terrainGradientDot(cell + int2(1, 1), local - float2(1, 1));
	return lerp(lerp(bottomLeft, bottomRight, blend.x),
		lerp(topLeft, topRight, blend.x), blend.y);
}

float terrainHeight(float2 worldXY) {
	const float featureSize = 128.0f;
	const float heightScale = 24.0f;
	const int octaves = 5;
	float2 samplePosition = worldXY / featureSize;
	float height = 0.0f;
	float amplitude = 1.0f;
	float totalAmplitude = 0.0f;

	for (int octave = 0; octave < octaves; ++octave) {
		height += terrainNoise(samplePosition) * amplitude;
		totalAmplitude += amplitude;
		samplePosition *= 2.0f;
		amplitude *= 0.5f;
	}
	return heightScale * (height / totalAmplitude);
}

[shader("domain")]
[domain("quad")]
VSOutput domainMain(float2 uv : SV_DomainLocation, OutputPatch<ControlPoint, 4> patch) {
	VSOutput output;
	// Increasing u moves from the left corner to the right corner on each edge.
	float3 bottom = lerp(patch[3].inPosition, patch[0].inPosition, uv.x);
	float3 top = lerp(patch[2].inPosition, patch[1].inPosition, uv.x);
	float3 position = lerp(bottom, top, uv.y);
	position.z += terrainHeight(position.xy);
	output.pos = mul(ubo.projection, mul(ubo.view, float4(position, 1.0)));
	const float colorHeightRange = 6.0f;
	const float3 valleyColor = float3(0.025f, 0.10f, 0.32f);
	const float3 midColor = float3(0.16f, 0.50f, 0.20f);
	const float3 peakColor = float3(1.0f, 0.79f, 0.28f);
	float heightBlend = saturate(abs(position.z) / colorHeightRange);
	output.color = lerp(midColor, position.z < 0.0f ? valleyColor : peakColor, heightBlend);
	return output;
}

struct AxisInput{
	float3 inPosition;
	float3 inColor;
};

[shader("vertex")]
VSOutput overlayVertMain(AxisInput input) {
	VSOutput output;
	// Matrix times vector, written using the three uploaded rotation columns.
	float3 direction = overlay.worldXInCameraSpace.xyz * input.inPosition.x
		+ overlay.worldYInCameraSpace.xyz * input.inPosition.y
		+ overlay.worldZInCameraSpace.xyz * input.inPosition.z;
	// Orthographic projection: an axis viewed end-on naturally shrinks to zero.
	// The viewport already flips Y; maximum displayed length is 50 pixels.
	float2 ndc = direction.xy * 50.0 * 2.0 / overlay.framebufferSize;
	output.pos = float4(ndc, 0.0, 1.0);
	output.color = input.inColor;
	return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_Target {
	return float4(vertIn.color, 1.0);
}
