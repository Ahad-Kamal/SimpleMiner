#pragma once
#include "Game/Gameplay/Block.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
class VertexBuffer;
class IndexBuffer;

//-----------------------------------------------------------------------------------------------
class Chunk
{
public:
	Chunk() = delete;
	Chunk( IntVec2 chunkCoord );
	~Chunk();

	void Update();
	void Render() const;

	void CreateBlocks();
	void CreateBlock( int xLength, int yWidth, int zHeight );

	IntVec2 ChunkCoordToGlobalCoord( IntVec2 chunkCoord );

public:
	Blocks m_blocks;
	IntVec2 m_chunkCoord;

private:
	VertexList m_vertices;
	IndexList m_indices;

	VertexBuffer* m_vbo;
	IndexBuffer* m_ibo;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Chunk*> Chunks;