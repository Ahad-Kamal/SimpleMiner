#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"


//-----------------------------------------------------------------------------------------------
World::World()
{
	m_chunkTexture = &g_terrainSpriteSheet->GetTexture();

	Chunk* chunk1 = new Chunk( IntVec2(), this );
	m_chunks.push_back( chunk1 );

	Chunk* chunk2 = new Chunk( IntVec2( 2, -1 ), this );
	m_chunks.push_back( chunk2 );

	Chunk* chunk3 = new Chunk( IntVec2( 2, 0 ), this );
	m_chunks.push_back( chunk3 );

	Chunk* chunk4 = new Chunk( IntVec2( 2, 1 ), this );
	m_chunks.push_back( chunk4 );
}

//-----------------------------------------------------------------------------------------------
World::~World()
{
	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		delete m_chunks[ chunkIndex ];
		m_chunks[ chunkIndex ] = nullptr;
	}
}

//-----------------------------------------------------------------------------------------------
void World::Update()
{
	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		m_chunks[ chunkIndex ]->Update();
	}
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		m_chunks[ chunkIndex ]->Render();
	}
}