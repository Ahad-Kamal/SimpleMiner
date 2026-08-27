#include "Game/Gameplay/World.hpp"


//-----------------------------------------------------------------------------------------------
World::World()
{
	Chunk* newChunk = new Chunk( IntVec2() );
	m_chunks.push_back( newChunk );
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