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
VSOutput vertMain(VsInput input) {
	VSOutput output;
	output.pos = mul(ubo.projection, mul(ubo.view, mul(ubo.model, float4(input.inPosition, 0.0, 1.0))));
	output.color = input.inColor;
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
