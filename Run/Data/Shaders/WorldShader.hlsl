//------------------------------------------------------------------------------------------------
struct VertexInput
{
	float3 modelPosition : POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
	float3 modelTangent : TANGENT;
	float3 modelBitangent : BITANGENT;
	float3 modelNormal : NORMAL;
};

//------------------------------------------------------------------------------------------------
struct PixelInput
{
    float4 clipPosition : SV_Position;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
    float3 worldPosition : WORLD_POSITION;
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
cbuffer WorldConstants : register( b8 )
{
    float3 CameraPosition;
    float padding;
    float4 IndoorLightColor;
    float4 OutdoorLightColor;
    float4 SkyColor;
    float MinFogDistance;
    float MaxFogDistance;
    float MinFogPercent;
    float MaxFogPercent;
};

//------------------------------------------------------------------------------------------------
Texture2D diffuseTexture : register(t0);

//------------------------------------------------------------------------------------------------
SamplerState diffuseSampler : register(s0);

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
{
	float4 modelPosition = float4( input.modelPosition, 1.f );
	float4 worldSpacePosition = mul( ModelToWorldTransform, modelPosition );
	float4 cameraSpacePosition = mul( WorldToCameraTransform, worldSpacePosition );
	float4 renderSpacePosition = mul( CameraToRenderTransform, cameraSpacePosition );
	float4 clipSpacePosition = mul( RenderToClipTransform, renderSpacePosition );

	PixelInput vsOutput;
	vsOutput.clipPosition = clipSpacePosition;
	vsOutput.color = input.color;
	vsOutput.uv = input.uv;
	vsOutput.worldPosition = worldSpacePosition.xyz;
	return vsOutput;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
	float4 textureColor = diffuseTexture.Sample( diffuseSampler, input.uv );
	float4 modelColor = ModelColor;
	float4 baseColor = textureColor * modelColor;
	
	float4 faceLightColor = input.color.bbbb;
	float4 outdoorLightColor = input.color.rrrr;
	float4 indoorLightColor = input.color.gggg;
	float4 lightColor = faceLightColor * ( 1.f - ( 1.f - indoorLightColor ) * ( 1.f - outdoorLightColor ) );
	float4 litColor = baseColor * float4( lightColor.rgb, 1.f );
	
    float distance = length( CameraPosition - input.worldPosition.xyz );
    float fogPercent = ( distance - MinFogDistance ) / ( MaxFogDistance - MinFogDistance );
    fogPercent = clamp( fogPercent, MinFogPercent, MaxFogPercent );
	
    float4 color = lerp( litColor, SkyColor, fogPercent );
	//float4 color = litColor;
	
	clip( color.a - 0.01f );
	return float4( color );
}
