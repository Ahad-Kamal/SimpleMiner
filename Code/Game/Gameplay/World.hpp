#pragma once
#include "Game/Gameplay/Chunk.hpp"
#include <unordered_map>
#include <unordered_set>


//-----------------------------------------------------------------------------------------------
class Texture;
class Player;

//-----------------------------------------------------------------------------------------------
typedef std::unordered_map<IntVec2, Chunk*> ChunkMap;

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

private:
	void AddDebugForChunk( IntVec2 chunkCoord );
	void GenerateBlocksForChunk( Chunk* chunk );
	IntVec2 GetNextNearestCoord( IntVec2 currentCoord );

public:
	//ChunkMap m_chunks;
	ChunkMap m_activeChunks;
	Texture* m_chunkTexture = nullptr;
	Player* m_player = nullptr;
	
private:
	VertexList m_debugVertices;
	IndexList m_debugIndices;

	VertexBuffer* m_debugVBO;
	IndexBuffer* m_debugIBO;
};