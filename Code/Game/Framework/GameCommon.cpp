#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"


//-----------------------------------------------------------------------------------------------
SoundID audio_music;
SoundID audio_selectSound;
SoundID audio_testSound;

//-----------------------------------------------------------------------------------------------
void CreateSounds()
{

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