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
	void RenderForShadow() const;

	void GetNeighbors();

	void CreateBlocks();
	void CreateBlock( IntVec3 const& globalCoord, int index );

	void RemoveBlock( IntVec3 const& globalCoord );
	void RemoveBlock( int blockIndex );

	void AddBlock( int blockIndex, BlockType type );
	void AddVertsForBlock( BlockDefinition const& blockType, Vec3 const& coord, int index );

	void SaveChunk();
	void LoadChunk();

	void GenerateBlocks();
	void InitializeLighting();

	// Chunk generation helper functions
	void AddTreeIfAble( Vec2 globalCoords, BiomeType biome, int index );

	static PiecewiseCurve1D CreateContinentalHeightCurve();
	static PiecewiseCurve1D CreateContinentalSquashCurve();
	static PiecewiseCurve1D CreateErosionHeightCurve();
	static PiecewiseCurve1D CreateErosionSquashCurve();
	static PiecewiseCurve1D CreatePeaksAndValleysHeightCurve();
	static PiecewiseCurve1D CreatePeaksAndValleysSquashCurve();

	bool ReplaceBlockType( Block& block, BiomeType biome, int height, float temperature, int index );
	static BiomeType GetBiomeType( float continentalness, float erosion, float peaksValleys, float temperature, float humidity );

	static BiomeType GetCoastalBiome( float erosion, float peaksValleys, float temperature, float humidity );
	static BiomeType GetNearInlandBiome( float erosion, float peaksValleys, float temperature, float humidity );
	static BiomeType GetMidInlandBiome( float erosion, float peaksValleys, float temperature, float humidity );
	static BiomeType GetFarInlandBiome( float erosion, float peaksValleys, float temperature, float humidity );

	static BiomeType GetBeachBiome( float temperature );
	static BiomeType GetBadlandBiome( float humdity );
	static BiomeType GetMiddleBiome( float temperature, float humidity );
	static BiomeType GetOceanBiome( float temperature );
	static BiomeType GetDeepOceanBiome( float temperature );

	static bool IsStoneish( BlockType type );
	static bool IsTreeish( BlockType type );
	static bool IsLog( BlockType type );
	static bool IsLeaf( BlockType type );
	static bool IsSnowy( BlockType type );

	static BlockType GetLeafTypeFromLog( BlockType logType, bool isSnowy );

	void AddDebug();

public:
	Blocks m_blocks;
	IntVec2 m_coords;
	AABB3 m_bounds;

	Chunk* m_northNeighbor = nullptr;
	Chunk* m_eastNeighbor = nullptr;
	Chunk* m_southNeighbor = nullptr;
	Chunk* m_westNeighbor = nullptr;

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
	bool m_canRender = false;
	bool m_isBuilt = false;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Chunk*> Chunks;