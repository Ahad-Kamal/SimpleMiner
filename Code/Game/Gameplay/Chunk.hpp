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
	Chunk( IntVec2 const& chunkCoord, World* owner, bool canRender = true );
	~Chunk();

	void Update();
	void Render() const;

	void CreateBlocks();
	void CreateBlock( IntVec3 const& globalCoord, BlockType type, int index );

	void RemoveBlock( IntVec3 const& globalCoord );
	void RemoveBlock( int blockIndex );

	void AddBlock( int blockIndex, BlockType type );
	void AddVertsForBlock( BlockDefinition const& blockType, Vec3 const& coord, int index );

	void SaveChunk();
	void LoadChunk();

	void GenerateBlocks();
	void AddDebug();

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

	VertexList m_debugVertices;
	IndexList m_debugIndices;

	VertexBuffer* m_debugVBO;
	IndexBuffer* m_debugIBO;

public:
	bool m_isDirty = false;
	bool m_needsSaving = true;
	bool m_canRender = true;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Chunk*> Chunks;