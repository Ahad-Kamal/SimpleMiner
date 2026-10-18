#pragma once
#include "Game/Gameplay/Block.hpp"
#include "Game/Gameplay/Definitions/BlockDefinition.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/Curve1D.hpp"
#include <atomic>


//-----------------------------------------------------------------------------------------------
class VertexBuffer;
class IndexBuffer;
class World;

//-----------------------------------------------------------------------------------------------
enum class ChunkState
{
	IDLE,

	ACTIVATING_QUEUED_GENERATE,
	ACTIVATING_GENERATING,
	ACTIVATING_GENERATE_COMPLETED,

	ACTIVATING_QUEUED_LOAD,
	ACTIVATING_LOADING,
	ACTIVATING_LOAD_COMPLETE,

	DEACTIVATING_QUEUED_SAVE,
	DEACTIVATING_SAVING,
	DEACTIVATING_SAVE_COMPLETE,

	NUM_STATES
};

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
	static PiecewiseCurve1D CreateContinentalHeightCurve();
	static PiecewiseCurve1D CreateContinentalSquashCurve();
	static PiecewiseCurve1D CreateErosionHeightCurve();
	static PiecewiseCurve1D CreateErosionSquashCurve();
	static PiecewiseCurve1D CreatePeaksAndValleysHeightCurve();
	static PiecewiseCurve1D CreatePeaksAndValleysSquashCurve();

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
	std::atomic<ChunkState> m_state = ChunkState::IDLE;
	bool m_isDirty = false;
	bool m_needsSaving = true;
	bool m_canRender = true;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Chunk*> Chunks;