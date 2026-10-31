//------------------------------------------------------------------------------------------------
struct vs_input_t
{
	float3 modelPosition : POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
	float3 modelTangent : TANGENT;
	float3 modelBitangent : BITANGENT;
	float3 modelNormal : NORMAL;
};

//------------------------------------------------------------------------------------------------
struct v2p_t
{
	float4 clipSpacePosition : SV_Position;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
};

//------------------------------------------------------------------------------------------------
cbuffer CameraConstants : register(b2)
{
	float4x4 WorldToCameraTransform;	// View transform
	float4x4 CameraToRenderTransform;	// Non-standard transform from game to DirectX conventions
	float4x4 RenderToClipTransform;		// Projection transform
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register(b3)
{
	float4x4 ModelToWorldTransform;		// Model transform
	float4 ModelColor;
};

//------------------------------------------------------------------------------------------------
Texture2D diffuseTexture : register(t0);

//------------------------------------------------------------------------------------------------
SamplerState diffuseSampler : register(s0);

//------------------------------------------------------------------------------------------------
v2p_t VertexMain( vs_input_t input )
{
	float4 modelPosition = float4( input.modelPosition, 1.f );
	float4 worldSpacePosition = mul( ModelToWorldTransform, modelPosition );
	float4 cameraSpacePosition = mul( WorldToCameraTransform, worldSpacePosition );
	float4 renderSpacePosition = mul( CameraToRenderTransform, cameraSpacePosition );
	float4 clipSpacePosition = mul( RenderToClipTransform, renderSpacePosition );

	v2p_t v2p;
	v2p.clipSpacePosition = clipSpacePosition;
	v2p.color = input.color;
	v2p.uv = input.uv;
	return v2p;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( v2p_t input ) : SV_Target0
{
	float4 textureColor = diffuseTexture.Sample(diffuseSampler, input.uv);
	float4 faceLightColor = input.color.bbbb;
	float4 modelColor = ModelColor;
	float4 color = textureColor * faceLightColor * modelColor;
	clip( color.a - 0.01f );
	return float4( color );
}
