#include "Game/Gameplay/Chunk.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
Chunk::Chunk( IntVec2 chunkCoord )
	: m_chunkCoord( chunkCoord )
{
	// Reserve space for vector
	// 16x16x128
	m_blocks.reserve( 32768 );

	// Create Buffers
	// Note: maybe try guessing size?
	m_vbo = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( 1 ), sizeof( Vertex ) );
	m_ibo = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( 1 ) );

	CreateBlocks();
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
	g_engine->m_render->RenderSetup();
	//g_engine->m_render->DrawVertexArray( m_vertices, m_indices, m_vbo, m_ibo );
	g_engine->m_render->DrawVertexArrayNoCopy( static_cast<unsigned int>( m_indices.size() ), m_vbo, m_ibo );
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBlocks()
{
	IntVec2 globalCoord = ChunkCoordToGlobalCoord( m_chunkCoord );

	for( int z = 0; z < CHUNK_MAX_Z; z++ )
	{
		for( int y = 0; y < CHUNK_MAX_Y; y++ )
		{
			for( int x = 0; x < CHUNK_MAX_X; x++ )
			{
				IntVec2 globalPos = IntVec2( x + globalCoord.x, y + globalCoord.y );
				int terrainHeightZ = 50 + ( globalPos.x / 3 ) + ( globalPos.y / 5 ) + g_rng->RollRandomIntInRange( 0, 1 );

				if( z < terrainHeightZ )
				{
					CreateBlock( globalPos.x, globalPos.y, z );
				}
				else
				{
				}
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
void Chunk::CreateBlock( int xLength, int yWidth, int zHeight )
{
	Block newBlock = Block( BlockType::STONE );
	m_blocks.push_back( newBlock );

	int colorLayer = zHeight % 6;
	float xCoord = static_cast<float>( xLength );
	float yCoord = static_cast<float>( yWidth );
	float zCoord = static_cast<float>( zHeight );
	switch( colorLayer )
	{
		case 0:
			AddVertsForCube( m_vertices, m_indices, AABB3( xCoord, yCoord, zCoord, xCoord + 1.f, yCoord + 1.f, zCoord + 1.f ), Rgba8::RED );
			break;

		case 1:
			AddVertsForCube( m_vertices, m_indices, AABB3( xCoord, yCoord, zCoord, xCoord + 1.f, yCoord + 1.f, zCoord + 1.f ), Rgba8::ORANGE );
			break;

		case 2:
			AddVertsForCube( m_vertices, m_indices, AABB3( xCoord, yCoord, zCoord, xCoord + 1.f, yCoord + 1.f, zCoord + 1.f ), Rgba8::YELLOW );
			break;

		case 3:
			AddVertsForCube( m_vertices, m_indices, AABB3( xCoord, yCoord, zCoord, xCoord + 1.f, yCoord + 1.f, zCoord + 1.f ), Rgba8::GREEN );
			break;

		case 4:
			AddVertsForCube( m_vertices, m_indices, AABB3( xCoord, yCoord, zCoord, xCoord + 1.f, yCoord + 1.f, zCoord + 1.f ), Rgba8::BLUE );
			break;

		case 5:
			AddVertsForCube( m_vertices, m_indices, AABB3( xCoord, yCoord, zCoord, xCoord + 1.f, yCoord + 1.f, zCoord + 1.f ), Rgba8::PURPLE );
			break;
	}
}

//-----------------------------------------------------------------------------------------------
IntVec2 Chunk::ChunkCoordToGlobalCoord( IntVec2 chunkCoord )
{
	int x = chunkCoord.x * 16;
	int y = chunkCoord.y * 16;

	return IntVec2( x, y );
}
