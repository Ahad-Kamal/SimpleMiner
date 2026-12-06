#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"


//-----------------------------------------------------------------------------------------------
SoundID audio_music;
SoundID audio_selectSound;
SoundID audio_testSound;
ConstantBuffer* g_worldCBO = nullptr;
ConstantBuffer* g_shadowCBO = nullptr;

//-----------------------------------------------------------------------------------------------
void CreateSounds()
{

}

//-----------------------------------------------------------------------------------------------
void CreateWorldCBO()
{
	g_worldCBO = g_engine->m_render->CreateConstantBuffer( sizeof( WorldConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteWorldCBO()
{
	delete g_worldCBO;
	g_worldCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void SetWorldConstants( Vec3 const& cameraPosition, Vec4 const& outdoorColor, Vec4 const& skyColor, Vec3 const& sunDirection )
{
	WorldConstants worldConstants;
	worldConstants.c_cameraPosition = cameraPosition;
	worldConstants.c_sunDirection = sunDirection;/* Vec3( 1.f, 0.f, -1.f )*/
	worldConstants.c_sunIntensity = 1.f;
	worldConstants.c_indoorLightColor = Vec4( 255, 230, 204, 255 ).ConvertFromColor();
	worldConstants.c_outdoorLightColor = outdoorColor;
	worldConstants.c_skyColor = skyColor;
	worldConstants.c_maxFogDistance = CHUNK_ACTIVATION_RANGE - ( 2 * CHUNK_SIZE_X );
	worldConstants.c_minFogDistance = worldConstants.c_maxFogDistance * 0.2f;
	worldConstants.c_maxFogPercert = 1.f;
	worldConstants.c_minFogPercent = 0.1f;

	g_engine->m_render->CopyCPUToGPU( &worldConstants, sizeof( WorldConstants ), g_worldCBO );
	g_engine->m_render->BindConstantBuffer( k_worldConstantSlot, g_worldCBO );
}

//-----------------------------------------------------------------------------------------------
void CreateShadowCBO()
{
	g_shadowCBO = g_engine->m_render->CreateConstantBuffer( sizeof( ShadowConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteShadowCBO()
{
	delete g_shadowCBO;
	g_shadowCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void SetShadowConstants( Mat44 const& worldToLightClipTransform )
{
	ShadowConstants shadowConstants;
	shadowConstants.c_worldToLightClipTransform = worldToLightClipTransform;

	g_engine->m_render->CopyCPUToGPU( &shadowConstants, sizeof( ShadowConstants ), g_shadowCBO );
	g_engine->m_render->BindConstantBuffer( k_shadowConstantSlot, g_shadowCBO );
}

//-----------------------------------------------------------------------------------------------
int LocalCoordsToIndex( const IntVec3& localCoords )
{
	return localCoords.x | localCoords.y << CHUNK_BITS_X | localCoords.z << ( CHUNK_BITS_X + CHUNK_BITS_Y );
}

//-----------------------------------------------------------------------------------------------
int LocalCoordsToIndex( int x, int y, int z )
{
	return x | y << CHUNK_BITS_X | z << ( CHUNK_BITS_X + CHUNK_BITS_Y );
}

//-----------------------------------------------------------------------------------------------
int IndexToLocalX( int index )
{
	return index & CHUNK_MASK_X;
}

//-----------------------------------------------------------------------------------------------
int IndexToLocalY( int index )
{
	return ( index & CHUNK_MASK_Y ) >> CHUNK_BITS_X;
}

//-----------------------------------------------------------------------------------------------
int IndexToLocalZ( int index )
{
	return ( index & CHUNK_MASK_Z ) >> ( CHUNK_BITS_X + CHUNK_BITS_Y );
}

//-----------------------------------------------------------------------------------------------
IntVec3 IndexToLocalCoords( int index )
{
	int x = index & CHUNK_MASK_X;
	int y = ( index & CHUNK_MASK_Y ) >> CHUNK_BITS_X;
	int z = ( index & CHUNK_MASK_Z ) >> ( CHUNK_BITS_X + CHUNK_BITS_Y );

	return IntVec3( x, y, z );
}

//-----------------------------------------------------------------------------------------------
int GlobalCoordsToIndex( const IntVec3& globalCoords )
{
	int x = globalCoords.x & 15;
	int y = globalCoords.y & 15;
	int z = globalCoords.z & 127;

	return x | y << CHUNK_BITS_X | z << ( CHUNK_BITS_X + CHUNK_BITS_Y );
}

//-----------------------------------------------------------------------------------------------
int GlobalCoordsToIndex( int x, int y, int z )
{
	x = x & 15;
	y = y & 15;
	z = z & 127;

	return x | y << CHUNK_BITS_X | z << ( CHUNK_BITS_X + CHUNK_BITS_Y );
}

//-----------------------------------------------------------------------------------------------
IntVec2 GetChunkCoords( const IntVec3& globalCoords )
{
	int x = globalCoords.x >> CHUNK_BITS_X;
	int y = globalCoords.y >> CHUNK_BITS_Y;

	return IntVec2( x, y );
}

//-----------------------------------------------------------------------------------------------
IntVec2 GetChunkCenter( const IntVec2& chunkCoords )
{
	IntVec3 chunkGlobalCoord = ChunkCoordsToGlobalCoords( chunkCoords );
	return IntVec2( chunkGlobalCoord.x + 8, chunkGlobalCoord.y + 8 );
}

//-----------------------------------------------------------------------------------------------
IntVec3 GlobalCoordsToLocalCoords( const IntVec3& globalCoords )
{
	int x = globalCoords.x & 15;
	int y = globalCoords.y & 15;

	return IntVec3( x, y, globalCoords.z );
}

//-----------------------------------------------------------------------------------------------
IntVec3 GetGlobalCoords( const IntVec2& chunkCoords, int blockIndex )
{
	IntVec3 localCoords = IndexToLocalCoords( blockIndex );
	IntVec3 globalCoords = ChunkCoordsToGlobalCoords( chunkCoords ) + localCoords;

	return globalCoords;
}

//-----------------------------------------------------------------------------------------------
IntVec3 GetGlobalCoords( const IntVec2& chunkCoords, const IntVec3& localCoords )
{
	IntVec3 globalCoords = ChunkCoordsToGlobalCoords( chunkCoords ) + localCoords;

	return globalCoords;
}

//-----------------------------------------------------------------------------------------------
IntVec3 GetGlobalCoords( const Vec3& position )
{
	int x = static_cast<int>( position.x );
	int y = static_cast<int>( position.y );
	int z = static_cast<int>( position.z );

	return IntVec3( x, y, z );
}

//-----------------------------------------------------------------------------------------------
IntVec2 GetGlobalCoords( IntVec2 const& chunkCoords, const IntVec2& localCoords )
{
	IntVec3 globalCoords = ChunkCoordsToGlobalCoords( chunkCoords ) + localCoords;

	return IntVec2( globalCoords );
}

//-----------------------------------------------------------------------------------------------
IntVec3 ChunkCoordsToGlobalCoords( IntVec2 const& chunkCoord )
{
	int x = chunkCoord.x << CHUNK_BITS_X;
	int y = chunkCoord.y << CHUNK_BITS_Y;

	return IntVec3( x, y );
}

//-----------------------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------
ChunkHeader::ChunkHeader()
{
	m_buffer.push_back( 'G' );
	m_buffer.push_back( 'C' );
	m_buffer.push_back( 'H' );
	m_buffer.push_back( 'K' );
	m_buffer.push_back( 1 );
	m_buffer.push_back( 4 );
	m_buffer.push_back( 4 );
	m_buffer.push_back( 7 );
}

//-----------------------------------------------------------------------------------------------
ChunkHeader::ChunkHeader( int formatVersion, int chunkSizeX, int chunkSizeY, int chunkSizeZ )
{
	m_buffer.push_back( 'G' );
	m_buffer.push_back( 'C' );
	m_buffer.push_back( 'H' );
	m_buffer.push_back( 'K' );
	m_buffer.push_back( static_cast<uint8_t>( formatVersion ) );
	m_buffer.push_back( static_cast<uint8_t>( chunkSizeX ) );
	m_buffer.push_back( static_cast<uint8_t>( chunkSizeY ) );
	m_buffer.push_back( static_cast<uint8_t>( chunkSizeZ ) );
}


//-----------------------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------
const int ChunkRun::RUN_LENGTH = 255;