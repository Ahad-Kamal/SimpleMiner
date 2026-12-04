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
	float4x4 c_worldToCameraTransform;	// View transform
	float4x4 c_cameraToRenderTransform;	// Non-standard transform from game to DirectX conventions
	float4x4 c_renderToClipTransform;		// Projection transform
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register(b3)
{
	float4x4 c_modelToWorldTransform;		// Model transform
	float4 c_modelColor;
};

//------------------------------------------------------------------------------------------------
cbuffer WorldConstants : register( b8 )
{
    float3 c_cameraPosition;
    float WORLD_EMPTY_PADDING;
    float4 c_indoorLightColor;
    float4 c_outdoorLightColor;
    float4 c_skyColor;
    float c_minFogDistance;
    float c_maxFogDistance;
    float c_minFogPercent;
    float c_maxFogPercent;
};

//------------------------------------------------------------------------------------------------
Texture2D diffuseTexture : register(t0);

//------------------------------------------------------------------------------------------------
SamplerState diffuseSampler : register(s0);

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
{
	float4 modelPosition = float4( input.modelPosition, 1.f );
	float4 worldSpacePosition = mul( c_modelToWorldTransform, modelPosition );
	float4 cameraSpacePosition = mul( c_worldToCameraTransform, worldSpacePosition );
	float4 renderSpacePosition = mul( c_cameraToRenderTransform, cameraSpacePosition );
	float4 clipSpacePosition = mul( c_renderToClipTransform, renderSpacePosition );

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
	float4 modelColor = c_modelColor;
	float4 baseColor = textureColor * modelColor;
	
	float4 faceLightColor = input.color.bbbb;
	float4 outdoorLightColor = input.color.rrrr;
	float4 indoorLightColor = input.color.gggg;
	float4 lightColor = faceLightColor * ( 1.f - ( 1.f - indoorLightColor ) * ( 1.f - outdoorLightColor ) );
	float4 litColor = baseColor * float4( lightColor.rgb, 1.f );
	
    float distance = length( c_cameraPosition - input.worldPosition.xyz );
    float fogPercent = ( distance - c_minFogDistance ) / ( c_maxFogDistance - c_minFogDistance );
    fogPercent = clamp( fogPercent, c_minFogPercent, c_maxFogPercent );
	
    float4 color = lerp( litColor, c_skyColor, fogPercent );
	//float4 color = litColor;
	
	clip( color.a - 0.01f );
	return float4( color );
}
