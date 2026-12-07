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
    float3 worldTangent : TANGENT;
    float3 worldBitangent : BITANGENT;
    float3 worldNormal : NORMAL;
};

//------------------------------------------------------------------------------------------------
cbuffer PerFrameConstants : register( b1 )
{
    float c_time;
    float3 c_cameraPosition;
    int c_debugID;
    float3 PER_FRAME_EMPTY_PADDING;
};

//------------------------------------------------------------------------------------------------
cbuffer CameraConstants : register( b2 )
{
	float4x4 c_worldToCameraTransform;	// View transform
	float4x4 c_cameraToRenderTransform;	// Non-standard transform from game to DirectX conventions
	float4x4 c_renderToClipTransform;		// Projection transform
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register( b3 )
{
	float4x4 c_modelToWorldTransform;		// Model transform
	float4 c_modelColor;
};

//------------------------------------------------------------------------------------------------
cbuffer WorldConstants : register( b8 )
{
    float3 c_position;
    float WORLD_EMPTY_PADDING;
    float3 c_sunDirection;
    float c_sunIntensity;
    float4 c_indoorLightColor;
    float4 c_outdoorLightColor;
    float4 c_skyColor;
    float c_minFogDistance;
    float c_maxFogDistance;
    float c_minFogPercent;
    float c_maxFogPercent;
};

//-----------------------------------------------------------------------------------------------
cbuffer ShadowConstants : register( b9 )
{
    float4x4 c_worldToLightClipTransform;    
}

#define PI 3.1415926535f

//------------------------------------------------------------------------------------------------
Texture2D albedoTexture : register( t0 );
Texture2D normalTexture : register( t1 );
Texture2D metallicTexture : register( t2 );
Texture2D roughnessTexture : register( t3 );
Texture2D aoTexture : register( t4 );
Texture2D shadowTexture : register( t5 );

//------------------------------------------------------------------------------------------------
SamplerState albedoSampler : register( s0 );
SamplerState normalSampler : register( s1 );
SamplerState metallicSampler : register( s2 );
SamplerState roughnessSampler : register( s3 );
SamplerState aoSampler : register( s4 );
SamplerComparisonState shadowSampler : register( s5 );

//-----------------------------------------------------------------------------------------------
float3 EncodeXYZtoRGB( float3 xyzInput )
{
    return ( xyzInput + 1.f ) * 0.5f;
}

//-----------------------------------------------------------------------------------------------
float3 DecodeRGBtoXYZ( float3 rgbInput )
{
    return ( rgbInput * 2.f ) - 1.f;
}

//-----------------------------------------------------------------------------------------------
float RangeMap( float inValue, float inStart, float inEnd, float outStart, float outEnd )
{
    float valueFromZeroToOne = ( inValue - inStart ) / ( inEnd - inStart );
    float outValue = outStart + valueFromZeroToOne * ( outEnd - outStart );
    return outValue;
}

//-----------------------------------------------------------------------------------------------
float SmoothStep3( float t )
{
    float partC = 3 * ( t * t ) * ( 1 - t );
    float partD = t * t * t;
    return partC + partD;
}

//-----------------------------------------------------------------------------------------------
// Trowbridge-Reitz GGX
float NormalDistFunction( float3 surfaceNormal, float3 halfNormal, float roughness )
{
    float a = roughness * roughness;
    float a2 = a * a;
	
    float numerator = a2;
    float denominator = PI * pow( pow( saturate( dot( surfaceNormal, halfNormal ) ), 2 ) * ( a2 - 1 ) + 1, 2 );
	
    return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
// SchlickGGX
float SchlickGGX( float3 surfaceNormal, float3 viewVector, float k )
{
    float numerator = saturate( dot( surfaceNormal, viewVector ) );
    float denominator = numerator * ( 1 - k ) + k;
	
    return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
// Smith's
float GeometryFunction( float3 surfaceNormal, float3 viewVector, float3 lightDirection, float roughness )
{
    float k = pow( roughness + 1, 2 ) / 8;
	
    float GsubV = SchlickGGX( surfaceNormal, viewVector, k );
    float GsubL = SchlickGGX( surfaceNormal, lightDirection, k );
	
    return GsubV * GsubL;
}

//-----------------------------------------------------------------------------------------------
// Fresnel-Schlick
float3 FresnelEquation( float3 halfNormal, float3 viewVector, float3 baseReflect )
{
    float3 F = baseReflect + ( 1 - baseReflect ) * pow( ( 1 - saturate( dot( halfNormal, viewVector ) ) ), 5 );
    return F;
}

//-----------------------------------------------------------------------------------------------
// Cook-Torrence
float3 BidirReflectDistFunction( float3 surfaceNormal, float3 halfNormal, float3 viewVector, float3 lightDirection, float roughness, float3 baseReflect )
{
    float3 numerator = NormalDistFunction( surfaceNormal, halfNormal, roughness ) * GeometryFunction( surfaceNormal, viewVector, lightDirection, roughness ) * FresnelEquation( halfNormal, viewVector, baseReflect );
    float NdotV = max( dot( surfaceNormal, viewVector ), 0.0f );
    float NdotL = max( dot( surfaceNormal, lightDirection ), 0.0f );

    float denominator = 4.0f * NdotV * NdotL;
	
    return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
float3 BidirReflectDistFunction( float D, float G, float3 F, float3 surfaceNormal, float3 viewVector, float3 lightDirection )
{
    float3 numerator = D * G * F;
    float denominator = 4 * max( dot( viewVector, surfaceNormal ), 0.f ) * max( dot( lightDirection, surfaceNormal ), 0.f );
	
    return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
float GetShadowValue( float3 worldPosition, float3 worldNormal )
{
    float shadowValue = 0.f;

    float4 lightClipPosition = mul( c_worldToLightClipTransform, float4( worldPosition, 1.f ) );

    if( lightClipPosition.w > 0.f )
    {
        float3 lightNDC = lightClipPosition.xyz / lightClipPosition.w;

        // If the position is inside the shadow map's range
        if( lightNDC.x >= -1.f && lightNDC.x <= 1.f && lightNDC.y >= -1.f && lightNDC.y <= 1.f && lightNDC.z >= 0.f && lightNDC.z <= 1.f )
        {
            // Convert NDC to texture UVs
            float2 shadowUV = float2( ( lightNDC.x * 0.5f ) + 0.5f, 0.5f - ( lightNDC.y * 0.5f ) );

            float bias = 0.0001f;
            float currentDepth = lightNDC.z - bias;

            // PCF                      
            float2 texelSize;
            shadowTexture.GetDimensions( texelSize.x, texelSize.y );
            texelSize = 1.f / texelSize;
            
            for( int x = -1; x <= 1; x++ )
            {
                for( int y = -1; y <= 1; y++ )
                {
                    float2 offset = float2( x, y ) * texelSize;
                    
                    shadowValue += shadowTexture.SampleCmpLevelZero( shadowSampler, shadowUV + offset, currentDepth );
                }
            }       
            
            shadowValue /= 9.f;
        }
    }

    return shadowValue;
}

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
{
	float4 modelPosition = float4( input.modelPosition, 1.f );
	float4 worldSpacePosition = mul( c_modelToWorldTransform, modelPosition );
	float4 cameraSpacePosition = mul( c_worldToCameraTransform, worldSpacePosition );
	float4 renderSpacePosition = mul( c_cameraToRenderTransform, cameraSpacePosition );
	float4 clipSpacePosition = mul( c_renderToClipTransform, renderSpacePosition );

    float3 worldTangent = mul( c_modelToWorldTransform, float4( input.modelTangent, 0.0f ) ).xyz;
    float3 worldBitangent = mul( c_modelToWorldTransform, float4( input.modelBitangent, 0.0f ) ).xyz;
    float3 worldNormal = mul( c_modelToWorldTransform, float4( input.modelNormal, 0.0f ) ).xyz;
    
	PixelInput vsOutput;
	vsOutput.clipPosition = clipSpacePosition;
	vsOutput.color = input.color;
	vsOutput.uv = input.uv;
	vsOutput.worldPosition = worldSpacePosition.xyz;
    vsOutput.worldNormal = worldNormal.xyz;
    vsOutput.worldTangent = worldTangent.xyz;
    vsOutput.worldBitangent = worldBitangent.xyz;
	return vsOutput;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
    // Get samples
	float4 albedoTexel = albedoTexture.Sample( albedoSampler, input.uv );
    float4 normalTexel = normalTexture.Sample( normalSampler, input.uv );
    float4 metallicTexel = metallicTexture.Sample( metallicSampler, input.uv );
    float4 roughnessTexel = roughnessTexture.Sample( roughnessSampler, input.uv );
    float4 aoTexel = aoTexture.Sample( aoSampler, input.uv );
    
    float metallic = saturate( metallicTexel.r );
    float roughness = max( roughnessTexel.r, 0.045f );
    float ao = aoTexel.r;
    
    // Base Color
	float4 modelColor = c_modelColor;
	float4 baseColor = albedoTexel * modelColor;
    
    // Lighting    
    float4 faceLightColor = input.color.bbbb;
    float4 outdoorLightColor = input.color.rrrr;
    float4 indoorLightColor = input.color.gggg;
    
    float4 outdoorLight = outdoorLightColor * c_skyColor;
    float4 indoorLight = indoorLightColor * c_indoorLightColor;
    
    float4 lightColor = faceLightColor * ( 1.f - ( 1.f - indoorLight ) * ( 1.f - outdoorLight ) );
    
    // TBN to World
    float3 worldPosition = input.worldPosition;
    float3 worldTangent = normalize( input.worldTangent );
    float3 worldBitangent = normalize( input.worldBitangent );
    float3 worldNormal = normalize( input.worldNormal );
    float3x3 tbnToWorld = float3x3( worldTangent, worldBitangent, worldNormal );
    
    // Micro normals
    //float3 sunDirection = normalize( float3( 1.f, 0.f, -1.f ) );
    float3 tbnMicroNormal = normalize( DecodeRGBtoXYZ( normalTexel.rgb ) );
    float3 worldMicroNormal = normalize( mul( tbnMicroNormal, tbnToWorld ) ); // surface normal
    float3 pixelToCameraNormal = normalize( c_cameraPosition - worldPosition ); // view vector
    float3 pixelToLightNormal = normalize( c_sunDirection ); // light direction
    float3 halfNormal = normalize( pixelToLightNormal + pixelToCameraNormal );
	
    // BRDF
    float3 baseReflectivity = float3( 0.04f, 0.04f, 0.04f );
    baseReflectivity = lerp( baseReflectivity, baseColor.rgb, metallic );
	
    float D = NormalDistFunction( worldMicroNormal, halfNormal, roughness );
    float G = GeometryFunction( worldMicroNormal, pixelToCameraNormal, pixelToLightNormal, roughness );
    float3 F = FresnelEquation( halfNormal, pixelToCameraNormal, baseReflectivity );
    float3 specular = BidirReflectDistFunction( D, G, F, worldMicroNormal, pixelToCameraNormal, pixelToLightNormal );
    
    // Energy Conservation
    float3 ks = F;
    float3 kd = ( 1.0f - ks ) * ( 1.0f - metallic );
    float3 diffuse = kd * ( baseColor.rgb / PI );
    
    // Light Radiance
    float3 directLighting = ( diffuse + specular ) * c_outdoorLightColor.rgb * c_sunIntensity * max( dot( worldMicroNormal, pixelToLightNormal ), 0.f );
    directLighting *= GetShadowValue( input.worldPosition, input.worldNormal );
    
	// Ambiance
    float3 ambientLighting = baseColor.rgb * lightColor.rgb * ao;
    
    // Final Color
    float4 finalColor = float4( ambientLighting + directLighting, baseColor.a );
    
    float distance = length( c_cameraPosition - input.worldPosition.xyz );
    float fogPercent = ( distance - c_minFogDistance ) / ( c_maxFogDistance - c_minFogDistance );
    fogPercent = clamp( fogPercent, c_minFogPercent, c_maxFogPercent );
	
    float4 color = lerp( finalColor, c_skyColor, fogPercent );	
	clip( color.a - 0.01f );
    
	return float4( color );
}
