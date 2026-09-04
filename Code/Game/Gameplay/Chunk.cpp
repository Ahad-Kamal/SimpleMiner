#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Chunk.hpp"
#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Definitions/BlockDefinition.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
Chunk::Chunk( IntVec2 const& chunkCoord, World* owner )
	: m_coords( chunkCoord )
	, m_owner( owner )
{
	// Reserve space for vector
	// 16x16x128
	m_blocks.reserve( BLOCKS_PER_CHUNK );

	//// Create empty blocks
	//for( int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; blockIndex++ )
	//{
	//	Block newBlock = Block( BlockType::STONE );
	//	m_blocks.push_back( newBlock );
	//}

	// Create Buffers
	// Note: maybe try guessing size?
	m_vbo = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( 1 ), sizeof( Vertex ) );
	m_ibo = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( 1 ) );

	CreateBlocks();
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
	IntVec3 globalCoords = ChunkCoordsToGlobalCoords( m_coords );

	int randValues[ 256 ];
	for( int i = 0; i < 256; i++ )
	{
		randValues[ i ] = g_rng->RollRandomIntInRange( 0, 1 );
	}

	for( int z = 0; z < CHUNK_SIZE_Z; z++ )
	{
		for( int y = 0; y < CHUNK_SIZE_Y; y++ )
		{
			for( int x = 0; x < CHUNK_SIZE_X; x++ )
			{
				IntVec2 globalPos = IntVec2( x + globalCoords.x, y + globalCoords.y );
				int terrainHeightZ = 50 + ( globalPos.x / 3 ) + ( globalPos.y / 5 ) + randValues[ x * y ];

				if( z < terrainHeightZ )
				{
					CreateBlock( IntVec3( globalPos.x, globalPos.y, z ), terrainHeightZ );
				}
				/*else if( z < CHUNK_MAX_Z / 2 )
				{
					BlockDefinition waterDef = BlockDefinition::s_blockDefs[ 8 ];
					Block newBlock = Block( BlockType::WATER );
					m_blocks.push_back( newBlock );
					AddVertsForBlock( waterDef, Vec3( static_cast<float>( globalPos.x ), static_cast<float>( globalPos.y ), static_cast<float>( z ) ) );
				}*/
				else
				{
					Block newBlock = Block( BlockType::AIR );
					m_blocks.push_back( newBlock );
				}

				//BlockType type = m_blocks[ GlobalCoordsToIndex( globalCoords ) ].m_type;
				//CreateBlock( globalCoords, type );
			}
		}
	}

	unsigned int numVertices = static_cast<unsigned int>( m_vertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( m_indices.size() );
	g_engine->m_render->CopyCPUToGPU( m_vertices.data(), numVertices * sizeof( Vertex ), m_vbo);
	g_engine->m_render->CopyCPUToGPU( m_indices.data(), numIndices * sizeof( unsigned int ), m_ibo);
}

//-----------------------------------------------------------------------------------------------
// Note: Do Blocks need to know their coords?
void Chunk::CreateBlock( IntVec3 const& globalCoord, int terrainHeight )
{
	//int colorLayer = zHeight % 6;
	float xCoord = static_cast<float>( globalCoord.x );
	float yCoord = static_cast<float>( globalCoord.y );
	float zCoord = static_cast<float>( globalCoord.z );

	BlockDefinition grassDef = BlockDefinition::s_blockDefs[ 1 ];
	BlockDefinition dirtDef = BlockDefinition::s_blockDefs[ 2 ];
	BlockDefinition stoneDef = BlockDefinition::s_blockDefs[ 3 ];
	BlockDefinition coalDef = BlockDefinition::s_blockDefs[ 4 ];
	BlockDefinition ironDef = BlockDefinition::s_blockDefs[ 5 ];
	BlockDefinition goldDef = BlockDefinition::s_blockDefs[ 6 ];
	BlockDefinition diamondDef = BlockDefinition::s_blockDefs[ 7 ];

	int randNum = g_rng->RollRandomIntLessThan( 1000 );
	int randDirtNum = g_rng->RollRandomIntInRange( 3, 4 );

	if( zCoord == terrainHeight - 1 )
	{
		Block newBlock = Block( BlockType::GRASS );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( grassDef, Vec3( xCoord, yCoord, zCoord ) );
	}
	else if( randDirtNum >= ( terrainHeight - zCoord ) )
	{
		Block newBlock = Block( BlockType::DIRT );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( dirtDef, Vec3( xCoord, yCoord, zCoord ) );
	}
	else if( randNum < 50 )
	{
		Block newBlock = Block( BlockType::COAL );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( coalDef, Vec3( xCoord, yCoord, zCoord ) );
	}
	else if( randNum < 70 )
	{
		Block newBlock = Block( BlockType::IRON );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( ironDef, Vec3( xCoord, yCoord, zCoord ) );
	}
	else if( randNum < 75 )
	{
		Block newBlock = Block( BlockType::GOLD );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( goldDef, Vec3( xCoord, yCoord, zCoord ) );
	}
	else if( randNum < 76 )
	{
		Block newBlock = Block( BlockType::DIAMOND );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( diamondDef, Vec3( xCoord, yCoord, zCoord ) );
	}
	else
	{
		Block newBlock = Block( BlockType::STONE );
		m_blocks.push_back( newBlock );
		AddVertsForBlock( stoneDef, Vec3( xCoord, yCoord, zCoord ) );
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBlock( IntVec3 const& globalCoord, BlockType type )
{
	float xCoord = static_cast<float>( globalCoord.x );
	float yCoord = static_cast<float>( globalCoord.y );
	float zCoord = static_cast<float>( globalCoord.z );

	BlockDefinition blockDef = BlockDefinition::s_blockDefs[ static_cast<int>( type ) ];
	AddVertsForBlock( blockDef, Vec3( xCoord, yCoord, zCoord ) );
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddVertsForBlock( BlockDefinition blockType, Vec3 const& coord )
{
	AABB3 bounds = AABB3( coord, Vec3( coord.x + 1.f, coord.y + 1.f, coord.z + 1.f ) );
	AABB2 topUVs = blockType.GetTopUVs();
	AABB2 sideUVs = blockType.GetSideUVs();
	AABB2 bottomUVs = blockType.GetBottomUVs();

	// +X Face
	AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), bounds.m_maxs, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( 230, 230, 230 ), sideUVs);
	// -X Face
	AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), bounds.m_mins, Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Rgba8( 230, 230, 230 ), sideUVs );
	// +Y Face
	AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8( 200, 200, 200 ), sideUVs );
	// -Y Face
	AddVertsForQuad3D( m_vertices, m_indices, bounds.m_mins, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( 200, 200, 200 ), sideUVs );
	// +Z Face
	AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8::WHITE, topUVs );
	// -Z Face
	AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), bounds.m_mins, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), Rgba8::WHITE, bottomUVs );
}