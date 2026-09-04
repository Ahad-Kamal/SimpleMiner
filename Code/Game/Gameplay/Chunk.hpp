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
	void CreateBlock( IntVec3 const& globalCoord, BlockType type );
	void CreateBlock( IntVec3 const& globalCoord, int terrainHeight );

	void AddVertsForBlock( BlockDefinition blockType, Vec3 const& coord );

public:
	Blocks m_blocks;
	IntVec2 m_coords;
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