#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Chunk.hpp"
#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Definitions/BlockDefinition.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"


//-----------------------------------------------------------------------------------------------
Chunk::Chunk( IntVec2 const& chunkCoord, World* owner )
	: m_coords( chunkCoord )
	, m_owner( owner )
{
	// Reserve space for vector
	// 16x16x128
	m_blocks.reserve( BLOCKS_PER_CHUNK );

	// Create empty blocks
	for( int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; blockIndex++ )
	{
		Block newBlock = Block( BlockType::AIR );
		m_blocks.push_back( newBlock );
	}

	// Create Buffers
	m_vertices.reserve( CHUNK_VERTEX_RESERVE_SIZE );
	m_indices.reserve( CHUNK_INDEX_RESERVE_SIZE );
	m_vbo = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( CHUNK_VERTEX_RESERVE_SIZE ), sizeof( Vertex ) );
	m_ibo = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( CHUNK_INDEX_RESERVE_SIZE ) );

	IntVec2 globalCoord = ChunkCoordsToGlobalCoords( m_coords );
	Vec3 globalPos = Vec3( static_cast<float>( globalCoord.x ), static_cast<float>( globalCoord.y ), 0.f ); 
	m_bounds = AABB3( globalPos, Vec3( globalPos.x + CHUNK_SIZE_X, globalPos.y + CHUNK_SIZE_Y, globalPos.z + CHUNK_SIZE_Z ) );
}

//-----------------------------------------------------------------------------------------------
Chunk::~Chunk()
{
	delete m_vbo;
	m_vbo = nullptr;

	delete m_ibo;
	m_ibo = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Chunk::Update()
{

}

//-----------------------------------------------------------------------------------------------
void Chunk::Render() const
{
	g_engine->m_render->RenderSetup( m_owner->m_chunkTexture );
	g_engine->m_render->DrawVertexArrayNoCopy( static_cast<unsigned int>( m_indices.size() ), m_vbo, m_ibo );

	// Uncomment this if you want the game to run like shit lol
	//g_engine->m_render->DrawVertexArray( m_vertices, m_indices, m_vbo, m_ibo );
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBlocks()
{
	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
			{
				int indexXYZ = LocalCoordsToIndex( indexX, indexY, indexZ );
				IntVec3 globalCoords = GetGlobalCoords( m_coords, indexXYZ );
				IntVec3 localCoords = GlobalCoordsToLocalCoords( globalCoords );
				BlockType type = m_blocks[ LocalCoordsToIndex( localCoords ) ].m_type;
				CreateBlock( globalCoords, type, indexXYZ );
			}
		}
	}

	unsigned int numVertices = static_cast<unsigned int>( m_vertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( m_indices.size() );
	g_engine->m_render->CopyCPUToGPU( m_vertices.data(), numVertices * sizeof( Vertex ), m_vbo );
	g_engine->m_render->CopyCPUToGPU( m_indices.data(), numIndices * sizeof( unsigned int ), m_ibo );
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBlock( IntVec3 const& globalCoord, BlockType type, int index  )
{
	float xCoord = static_cast<float>( globalCoord.x );
	float yCoord = static_cast<float>( globalCoord.y );
	float zCoord = static_cast<float>( globalCoord.z );

	BlockDefinition blockDef = BlockDefinition::s_blockDefs[ static_cast<int>( type ) ];
	if( blockDef.IsVisible() )
	{
		AddVertsForBlock( blockDef, Vec3( xCoord, yCoord, zCoord ), index );
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::RemoveBlock( IntVec3 const& globalCoord )
{
	IntVec3 localCoord = GlobalCoordsToLocalCoords( globalCoord );
	int blockIndex = LocalCoordsToIndex( localCoord );
	m_blocks[ blockIndex ].m_type = BlockType::AIR;
	m_isDirty = true;
}

//-----------------------------------------------------------------------------------------------
void Chunk::RemoveBlock( int blockIndex )
{
	m_blocks[ blockIndex ].m_type = BlockType::AIR;
	m_isDirty = true;
	m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddBlock( int blockIndex, BlockType type )
{
	m_blocks[ blockIndex ].m_type = type;
	m_isDirty = true;
	m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddVertsForBlock( BlockDefinition const& blockType, Vec3 const& coord, int index )
{
	AABB3 bounds = AABB3( coord, Vec3( coord.x + 1.f, coord.y + 1.f, coord.z + 1.f ) );
	AABB2 topUVs = blockType.GetTopUVs();
	AABB2 sideUVs = blockType.GetSideUVs();
	AABB2 bottomUVs = blockType.GetBottomUVs();

	BlockIterator currBlockIter = BlockIterator( this, index );
	BlockIterator eastNeighbor = currBlockIter.GetEastNeighbor();
	BlockIterator westNeighbor = currBlockIter.GetWestNeighbor();
	BlockIterator northNeighbor = currBlockIter.GetNorthNeighbor();
	BlockIterator southNeighbor = currBlockIter.GetSouthNeighbor();
	BlockIterator aboveNeighbor = currBlockIter.GetAboveNeighbor();
	BlockIterator belowNeighbor = currBlockIter.GetBelowNeighbor();

	// Check which faces need to be rendered based on if the block has a neighbor or if the neighbor isn't visible.
	// +X Face
	if( eastNeighbor.m_chunk == nullptr || eastNeighbor.m_blockIndex == -1 || !BlockDefinition::GetBlockDefFromType( eastNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), bounds.m_maxs, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( 230, 230, 230 ), sideUVs);
	}
	// -X Face
	if( westNeighbor.m_chunk == nullptr || westNeighbor.m_blockIndex == -1 || !BlockDefinition::GetBlockDefFromType( westNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), bounds.m_mins, Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Rgba8( 230, 230, 230 ), sideUVs );
	}
	// +Y Face
	if( northNeighbor.m_chunk == nullptr || northNeighbor.m_blockIndex == -1 || !BlockDefinition::GetBlockDefFromType( northNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8( 200, 200, 200 ), sideUVs );
	}
	// -Y Face
	if( southNeighbor.m_chunk == nullptr || southNeighbor.m_blockIndex == -1 || !BlockDefinition::GetBlockDefFromType( southNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, bounds.m_mins, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( 200, 200, 200 ), sideUVs );
	}
	// +Z Face
	if( aboveNeighbor.m_chunk == nullptr || aboveNeighbor.m_blockIndex == -1 || !BlockDefinition::GetBlockDefFromType( aboveNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8::WHITE, topUVs );
	}
	// -Z Face
	if( belowNeighbor.m_chunk == nullptr || belowNeighbor.m_blockIndex == -1 || !BlockDefinition::GetBlockDefFromType( belowNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), bounds.m_mins, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), Rgba8::WHITE, bottomUVs );
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::SaveChunk()
{
	std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", m_coords.x, m_coords.y );
	ChunkHeader header = ChunkHeader();
	ChunkRun run = ChunkRun();
	
	BlockType currentBlockRun = m_blocks[ 0 ].m_type;
	int currentRun = 1;

	for( int blockIndex = 1; blockIndex < m_blocks.size(); blockIndex++ )
	{
		BlockType currentBlockType = m_blocks[ blockIndex ].m_type;
		if( currentBlockRun == currentBlockType )
		{
			currentRun++;
			if( currentRun == ChunkRun::RUN_LENGTH )
			{
				run.m_buffer.push_back( static_cast<uint8_t>( currentBlockRun ) );
				run.m_buffer.push_back( static_cast<uint8_t>( currentRun ) );
				currentRun = 0;
			}
		}
		else
		{
			run.m_buffer.push_back( static_cast<uint8_t>( currentBlockRun ) );
			run.m_buffer.push_back( static_cast<uint8_t>( currentRun ) );
			currentBlockRun = currentBlockType;
			currentRun = 1;
		}
	}

	if( currentRun != 0 )
	{
		run.m_buffer.push_back( static_cast<uint8_t>( currentBlockRun ) );
		run.m_buffer.push_back( static_cast<uint8_t>( currentRun ) );
	}

	std::vector<uint8_t> finalBuffer = header.m_buffer;
	finalBuffer.reserve( 8 + BLOCKS_PER_CHUNK );
	finalBuffer.insert( finalBuffer.end(), run.m_buffer.begin(), run.m_buffer.end() );
	FileWriteFromBuffer( finalBuffer, fileName );
}

//-----------------------------------------------------------------------------------------------
void Chunk::LoadChunk()
{
	std::vector<uint8_t> inBuffer;
	std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", m_coords.x, m_coords.y );
	FileReadToBuffer( inBuffer, fileName );
	uint8_t* dataPointer = &inBuffer[ 0 ];
	uint8_t* endPointer = &inBuffer[ inBuffer.size() ];

	// Check if file is valid
	if( *dataPointer != 'G' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	if( *++dataPointer != 'C' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	if( *++dataPointer != 'H' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	if( *++dataPointer != 'K' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	dataPointer += 5;

	// Set types
	int blockIndex = 0;
	while( dataPointer != endPointer )
	{
		BlockType currentBlockRun = static_cast<BlockType>( *dataPointer++ );
		int currentRun = static_cast<int>( *dataPointer++ );
		for( int i = blockIndex; i < currentRun + blockIndex; i++ )
		{
			m_blocks[ i ].m_type = currentBlockRun;
		}
		blockIndex += currentRun;
	}
}
