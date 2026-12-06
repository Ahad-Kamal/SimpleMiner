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
cbuffer ModelConstants : register( b3 )
{
    float4x4 c_modelToWorldTransform; // Model transform
    float4 c_modelColor;
};

//-----------------------------------------------------------------------------------------------
cbuffer ShadowConstants : register( b9 )
{
    float4x4 c_worldToLightClipTransform;
}

//-----------------------------------------------------------------------------------------------
float4 VertexMain( VertexInput input ) : SV_POSITION
{
    float4 modelPosition = float4( input.modelPosition, 1.f );
    float4 worldPosition = mul( c_modelToWorldTransform, modelPosition );
    float4 lightClipPosition = mul( c_worldToLightClipTransform, worldPosition );
    
    return lightClipPosition;
}

float4 PixelMain() : SV_Target0
{
    return float4( 0.f, 0.f, 0.f, 0.f );
}