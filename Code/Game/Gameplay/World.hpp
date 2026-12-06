#pragma once
#include "Game/Gameplay/Chunk.hpp"
#include "Game/Gameplay/Entities/Prop.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Core/Clock.hpp"
#include <unordered_map>
#include <deque>


//-----------------------------------------------------------------------------------------------
class Texture;
class Player;
struct ShadowMap;
class Camera;

//-----------------------------------------------------------------------------------------------
typedef std::unordered_map<IntVec2, Chunk*> ChunkMap;
typedef std::deque<BlockIterator> BlockIterDeque;

namespace std
{
	template <>
	struct hash<IntVec2>
	{
		size_t operator()( const IntVec2& v ) const noexcept
		{
			size_t hash1 = std::hash<int>{}( v.x );
			size_t hash2 = std::hash<int>{}( v.y );

			return hash1 ^ ( hash2 + 0x9e3779b9 + ( hash1 << 6 ) + ( hash1 >> 2 ) );
			//return hash1 ^ ( hash2 << 1 );
		}
	};
}

//-----------------------------------------------------------------------------------------------
class World
{
public:
	World();
	~World();

	void Update( float deltaSeconds );
	void Render() const;

	void ActivateChunk( IntVec2 chunkCoord );
	void CreateChunkJob( IntVec2 chunkCoord );
	void ActivateCompletedChunks();

	void DeactivateChunk( IntVec2 chunkCoord );
	void DeactivateChunk( Chunk* chunkToDeactivate );
	void DeactivateAllChunks();

	bool CheckForDirtyChunks(); // returns true if dirty chunk was found
	void RegenerateChunk( IntVec2 chunkCoord );
	void RegenerateChunk( Chunk* chunk );

	unsigned int CalculateTotalChunkVertices();
	unsigned int CalculateTotalChunkIndices();

	void ProcessDirtyLighting();
	void ProcessNextDirtyLightBlock();
	void MarkLightingDirty( BlockIterator blockIter );
	void UndirtyAllBlocksInChunk( Chunk* chunk );
	void MarkLightingDirtyIfNotOpaque( BlockIterator blockIter );

	GameRaycastResult RaycastVsWorld( Vec3 const& rayStartPos, Vec3 const& rayFwdNormal, float rayMaxLength );
	void RaycastVsWorld( GameRaycastResult& raycast );
	bool IsPointInSolid( IntVec3 const& globalCoords );

private:
	void RenderShadowMap() const;

	void UpdateShadowCamera( Vec3 const& sunDirection, Vec3 const& focusPoint );
	Mat44 GetWorldToLightTransform() const;

	float GetTime();
	float GetTimeOfDay();

	void AddDebugForChunk( IntVec2 chunkCoord );
	IntVec2 GetNextNearestCoord( IntVec2 currentCoord );

public:
	ChunkMap m_activeChunks;
	BlockIterDeque m_dirtyBlocks;
	Player* m_player = nullptr;	

	Texture* m_chunkTexture = nullptr;
	Texture* m_chunkNormalTexture = nullptr;
	Texture* m_chunkMetalTexture = nullptr;
	Texture* m_chunkRoughTexture = nullptr;
	Texture* m_chunkAmbOclTexture = nullptr;

private:
	Clock* m_worldClock = nullptr;

	Camera*	m_shadowCamera = nullptr;
	ShadowMap* m_shadowMap = nullptr; // creation and deletion handled by Renderer
	
	VertexList m_sunVerts;
};