#pragma once
#include "Game/Gameplay/Block.hpp"
#include "Game/Gameplay/Definitions/BlockDefinition.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/AABB3.hpp"


//-----------------------------------------------------------------------------------------------
class VertexBuffer;
class IndexBuffer;
class World;

//-----------------------------------------------------------------------------------------------
class Chunk
{
	friend World;

public:
	Chunk() = delete;
	Chunk( IntVec2 const& chunkCoord, World* owner );
	~Chunk();

	void Update();
	void Render() const;

	void CreateBlocks();
	void CreateBlock( IntVec3 const& coord, int terrainHeight );
	void AddVertsForBlock( BlockDefinition blockType, Vec3 const& coord );

	IntVec2 ChunkCoordToGlobalCoord( IntVec2 chunkCoord );
	int GlobalPositionToBlockIndex( IntVec3 globalPos );

public:
	Blocks m_blocks;
	IntVec2 m_chunkCoord;
	AABB3 m_bounds;

private:
	World* m_owner;

	VertexList m_vertices;
	IndexList m_indices;

	VertexBuffer* m_vbo;
	IndexBuffer* m_ibo;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Chunk*> Chunks;