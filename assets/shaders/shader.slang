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
	factors.outer[0] = 2.0f; // Edge 0
	factors.outer[1] = 2.0f; // Edge 1
	factors.outer[2] = 2.0f; // Edge 2
	factors.outer[3] = 2.0f; // Edge 3
	factors.inner[0] = 2.0f; // Inner factor 0
	factors.inner[1] = 2.0f; // Inner factor 1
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

[shader("domain")]
[domain("quad")]
VSOutput domainMain(float2 uv : SV_DomainLocation, OutputPatch<ControlPoint, 4> patch) {
	VSOutput output;
	// Interpolate the positions of the control points based on the UV coordinates to get the final vertex position.
	float3 bottom = lerp(patch[0].inPosition, patch[3].inPosition, uv.x);
	float3 top = lerp(patch[1].inPosition, patch[2].inPosition, uv.x);
	float3 position = lerp(bottom, top, uv.y);
	output.pos = mul(ubo.projection, mul(ubo.view, float4(position, 1.0)));
	output.color =  patch[0].inColor; 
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
