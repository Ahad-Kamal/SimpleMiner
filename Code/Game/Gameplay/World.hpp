#pragma once
#include "Game/Gameplay/Chunk.hpp"


//-----------------------------------------------------------------------------------------------
class Texture;
class Player;

//-----------------------------------------------------------------------------------------------
class World
{
public:
	World();
	~World();

	void Update( float deltaSeconds );
	void Render() const;

	void GenerateBlocksForChunk( Chunk* chunk );

	unsigned int CalculateTotalChunkVertices();
	unsigned int CalculateTotalChunkIndices();

public:
	Chunks m_chunks;
	Texture* m_chunkTexture = nullptr;
	Player* m_player = nullptr;
	
private:
	VertexList m_debugVertices;
	IndexList m_debugIndices;

	VertexBuffer* m_debugVBO;
	IndexBuffer* m_debugIBO;
};