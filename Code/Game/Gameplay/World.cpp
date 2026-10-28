#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "ThirdParty/SquirrelNoise/Noise/SmoothNoise.hpp"
#include "ThirdParty/SquirrelNoise/Noise/RawNoise.hpp"
#include <cmath>


//-----------------------------------------------------------------------------------------------
class ChunkJob : public Job
{
public:
	virtual void Execute() override = 0;

	Chunk* m_chunk;
};

//-----------------------------------------------------------------------------------------------
class GenerateChunkJob : public ChunkJob
{
public:
	GenerateChunkJob() = delete;
	GenerateChunkJob( Chunk* chunk )
	{
		m_chunk = chunk;
		m_chunk->m_state = ChunkState::ACTIVATING_QUEUED_GENERATE;
	}

	virtual void Execute() override
	{
		m_chunk->m_state = ChunkState::ACTIVATING_GENERATING;
		m_chunk->GenerateBlocks();
		//m_chunk->CreateBlocks();
		m_chunk->m_state = ChunkState::ACTIVATING_GENERATE_COMPLETED;
	}
};

//-----------------------------------------------------------------------------------------------
class LoadChunkJob : public ChunkJob
{
public:
	LoadChunkJob() = delete;
	LoadChunkJob( Chunk* chunk )
	{
		m_chunk = chunk;
		m_chunk->m_state = ChunkState::ACTIVATING_QUEUED_LOAD;
	}

	virtual void Execute() override
	{
		m_chunk->m_state = ChunkState::ACTIVATING_LOADING;
		m_chunk->LoadChunk();
		m_chunk->CreateBlocks();
		m_chunk->m_state = ChunkState::ACTIVATING_LOAD_COMPLETE;
	}
};

//-----------------------------------------------------------------------------------------------
class SaveChunkJob : public ChunkJob
{
public:
	SaveChunkJob() = delete;
	SaveChunkJob( Chunk* chunk )
	{
		m_chunk = chunk;
		m_chunk->m_state = ChunkState::DEACTIVATING_QUEUED_SAVE;
	}

	virtual void Execute() override
	{
		m_chunk->m_state = ChunkState::DEACTIVATING_SAVING;
		m_chunk->SaveChunk();
		m_chunk->m_state = ChunkState::DEACTIVATING_SAVE_COMPLETE;
	}
};

//-----------------------------------------------------------------------------------------------
World::World()
{
	g_game->m_world = this;
	m_chunkTexture = &g_terrainSpriteSheet->GetTexture();

	m_player = new Player( Vec3( -30.f, -50.f, 200.f ), EulerAngles( 45.f, 45.f, 0.f ) );
	g_game->m_worldCamera->SetPosition( m_player->m_position );
	g_game->m_worldCamera->SetOrientation( m_player->m_orientation );

	m_activeChunks.reserve( MAX_ACTIVE_CHUNKS );
}

//-----------------------------------------------------------------------------------------------
World::~World()
{
	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		delete chunk;
		chunk = nullptr;
	}
}

//-----------------------------------------------------------------------------------------------
void World::Update( float deltaSeconds )
{	
	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		chunk->Update();
	}

	if( g_game->m_updateChunks )
	{
		// Only do one of these per frame
		// If there is a dirty chunk regenerate it

		if( CheckForDirtyChunks() )
		{
		}
		// Activate new chunk, if able
		IntVec2 currentChunkCoord = GetChunkCoords( IntVec3( m_player->m_position ) );
		if( m_activeChunks.size() < MAX_ACTIVE_CHUNKS )
		{
			IntVec2 nearestCoord = GetNextNearestCoord( currentChunkCoord );

			if( nearestCoord != IntVec2( INT_MAX, INT_MAX ) )
			{
				if( !( g_engine->m_jobSys && !g_engine->m_jobSys->m_workerThreads.empty() ) )
				{
					ActivateChunk( nearestCoord );
				}
				else
				{
					CreateChunkJob( nearestCoord );
				}
			}
		}
		// Deactivate any chunks too far away
		else
		{
			DeactivateChunk( currentChunkCoord );
		}
	}

	ActivateCompletedChunks();

	m_player->Update( deltaSeconds );
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		chunk->Render();
	}

	m_player->Render();
}

//-----------------------------------------------------------------------------------------------
void World::ActivateChunk( IntVec2 chunkCoord )
{
	Chunk* newChunk = new Chunk( chunkCoord, this );
	m_activeChunks.emplace( newChunk->m_coords, newChunk );

	std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", chunkCoord.x, chunkCoord.y );
	if( FileExists( fileName ) )
	{
		newChunk->LoadChunk();
		newChunk->CreateBlocks();
	}
	else
	{
		newChunk->GenerateBlocks();
		newChunk->CreateBlocks();
	}

	unsigned int numVertices = static_cast<unsigned int>( newChunk->m_vertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( newChunk->m_indices.size() );
	g_engine->m_render->CopyCPUToGPU( newChunk->m_vertices.data(), numVertices * sizeof( Vertex ), newChunk->m_vbo );
	g_engine->m_render->CopyCPUToGPU( newChunk->m_indices.data(), numIndices * sizeof( unsigned int ), newChunk->m_ibo );

	AddDebugForChunk( chunkCoord );
}

//-----------------------------------------------------------------------------------------------
void World::CreateChunkJob( IntVec2 chunkCoord )
{
	Chunk* newChunk = new Chunk( chunkCoord, this, false );
	m_activeChunks.emplace( newChunk->m_coords, newChunk );

	std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", chunkCoord.x, chunkCoord.y );
	if( FileExists( fileName ) )
	{
		LoadChunkJob* newChunkJob = new LoadChunkJob( newChunk );
		g_engine->m_jobSys->AddJob( newChunkJob );
	}
	else
	{
		GenerateChunkJob* newChunkJob = new GenerateChunkJob( newChunk );
		newChunkJob->m_chunk = newChunk;
		g_engine->m_jobSys->AddJob( newChunkJob );
	}
}

//-----------------------------------------------------------------------------------------------
void World::ActivateCompletedChunks()
{
	int chunksActivated = 0;

	while( true )
	{
		// Retrieve Job
		ChunkJob* completedJob = static_cast<ChunkJob*>( g_engine->m_jobSys->RetreiveNextCompletedJob() );
		if( !completedJob )
		{
			break;
		}

		// Check if job was a save job
		Chunk* completedChunk = completedJob->m_chunk;
		if( completedChunk->m_state == ChunkState::DEACTIVATING_SAVE_COMPLETE )
		{
			m_activeChunks.erase( completedChunk->m_coords );
			delete completedChunk;
			completedChunk = nullptr;
			delete completedJob;
			completedJob = nullptr;
			continue;
		}
		// Check if job was a generate or load job
		if( completedChunk->m_state != ChunkState::ACTIVATING_GENERATE_COMPLETED &&
			completedChunk->m_state != ChunkState::ACTIVATING_LOAD_COMPLETE )
		{
			delete completedJob;
			completedJob = nullptr;
			continue;
		}

		completedChunk->CreateBlocks();

		// Copy Vertex data to the GPU
		unsigned int numVertices = static_cast<unsigned int>( completedChunk->m_vertices.size() );
		unsigned int numIndices = static_cast<unsigned int>( completedChunk->m_indices.size() );
		g_engine->m_render->CopyCPUToGPU( completedChunk->m_vertices.data(), numVertices * sizeof( Vertex ), completedChunk->m_vbo );
		g_engine->m_render->CopyCPUToGPU( completedChunk->m_indices.data(), numIndices * sizeof( unsigned int ), completedChunk->m_ibo );

		AddDebugForChunk( completedChunk->m_coords );
		completedChunk->m_canRender = true;
		completedChunk->m_state = ChunkState::IDLE;

		delete completedJob;
		chunksActivated++;
	}
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateChunk( IntVec2 chunkCoord )
{
	IntVec2 farthestCoord;
	int farthestDist = CHUNK_DEACTIVATION_RANGE;
	bool chunkFound = false;

	for( auto& [coord, chunk] : m_activeChunks )
	{
		int distanceSqrd = GetDistanceSquared2D( chunkCoord, coord );
		if( distanceSqrd > farthestDist )
		{
			farthestCoord = coord;
			farthestDist = distanceSqrd;
			chunkFound = true;
		}
	}	

	if( !chunkFound )
	{
		return;
	}

	Chunk* chunkToDeactivate = m_activeChunks.at( farthestCoord );
	if( chunkToDeactivate->m_needsSaving && g_game->m_saveChunks )
	{
		if( !( g_engine->m_jobSys && !g_engine->m_jobSys->m_workerThreads.empty() ) )
		{
			chunkToDeactivate->SaveChunk();
			m_activeChunks.erase( farthestCoord );
			delete chunkToDeactivate;
			chunkToDeactivate = nullptr;
		}
		else
		{
			if( chunkToDeactivate->m_state == ChunkState::IDLE )
			{
				SaveChunkJob* newChunkJob = new SaveChunkJob( chunkToDeactivate );
				g_engine->m_jobSys->AddJob( newChunkJob );
			}
		}
	}
	else if( chunkToDeactivate->m_state == ChunkState::IDLE )
	{
		DeactivateChunk( chunkToDeactivate );
		m_activeChunks.erase( farthestCoord );
		delete chunkToDeactivate;
		chunkToDeactivate = nullptr;

	}
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateChunk( Chunk* chunkToDeactivate )
{
	if( chunkToDeactivate->m_needsSaving && g_game->m_saveChunks )
	{
		if( !( g_engine->m_jobSys && !g_engine->m_jobSys->m_workerThreads.empty() ) )
		{
			chunkToDeactivate->SaveChunk();
			delete chunkToDeactivate;
			chunkToDeactivate = nullptr;
		}
		else
		{
			if( chunkToDeactivate->m_state == ChunkState::IDLE )
			{
				chunkToDeactivate->SaveChunk();
				delete chunkToDeactivate;
				chunkToDeactivate = nullptr;
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateAllChunks()
{
	if( g_engine->m_jobSys && !g_engine->m_jobSys->m_workerThreads.empty() )
	{
		while( g_engine->m_jobSys->HasPendingJobs() || g_engine->m_jobSys->HasExecutingJobs() )
		{
		}

		ActivateCompletedChunks();
	}

	for( auto& [coord, chunk] : m_activeChunks )
	{
		DeactivateChunk( chunk );
	}

	m_activeChunks.clear();
}

//-----------------------------------------------------------------------------------------------
bool World::CheckForDirtyChunks()
{
	for( auto& [coord, chunk] : m_activeChunks )
	{
		if( chunk->m_isDirty )
		{
			RegenerateChunk( chunk );
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------------------------
void World::RegenerateChunk( IntVec2 chunkCoord )
{
	Chunk* chunk = m_activeChunks.at( chunkCoord );
	chunk->m_vertices.clear();
	chunk->m_indices.clear();

	chunk->CreateBlocks();

	unsigned int numVertices = static_cast<unsigned int>( chunk->m_vertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( chunk->m_indices.size() );
	g_engine->m_render->CopyCPUToGPU( chunk->m_vertices.data(), numVertices * sizeof( Vertex ), chunk->m_vbo );
	g_engine->m_render->CopyCPUToGPU( chunk->m_indices.data(), numIndices * sizeof( unsigned int ), chunk->m_ibo );

	chunk->m_isDirty = false;
	chunk->m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void World::RegenerateChunk( Chunk* chunk )
{
	chunk->m_vertices.clear();
	chunk->m_indices.clear();

	chunk->CreateBlocks();

	unsigned int numVertices = static_cast<unsigned int>( chunk->m_vertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( chunk->m_indices.size() );
	g_engine->m_render->CopyCPUToGPU( chunk->m_vertices.data(), numVertices * sizeof( Vertex ), chunk->m_vbo );
	g_engine->m_render->CopyCPUToGPU( chunk->m_indices.data(), numIndices * sizeof( unsigned int ), chunk->m_ibo );

	chunk->m_isDirty = false;
	chunk->m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
IntVec2 World::GetNextNearestCoord( IntVec2 currentCoord )
{
	IntVec2 nearestCoord = IntVec2( INT_MAX, INT_MAX );
	int nearestDist = CHUNK_ACTIVATION_RANGE * CHUNK_ACTIVATION_RANGE;

	int minX = currentCoord.x - CHUNK_ACTIVATION_RADIUS_X;
	int maxX = currentCoord.x + CHUNK_ACTIVATION_RADIUS_X;
	int minY = currentCoord.y - CHUNK_ACTIVATION_RADIUS_Y;
	int maxY = currentCoord.y + CHUNK_ACTIVATION_RADIUS_Y;

	for( int yCoord = minY; yCoord < maxY; yCoord++ )
	{
		for( int xCoord = minX; xCoord < maxX; xCoord++ )
		{
			IntVec2 coord = IntVec2( xCoord, yCoord );
			int distanceSqrd = GetDistanceSquared2D( currentCoord, coord );

			if( distanceSqrd < nearestDist )
			{
				if( m_activeChunks.find( coord ) == m_activeChunks.end() )
				{
					nearestCoord = coord;
					nearestDist = distanceSqrd;
				}
			}
		}
	}

	return nearestCoord;
}

//-----------------------------------------------------------------------------------------------
void World::AddDebugForChunk( IntVec2 chunkCoord )
{
	Chunk* chunk = m_activeChunks[ chunkCoord ];

	if( chunk )
	{
		chunk->AddDebug();
	}
}

//-----------------------------------------------------------------------------------------------
unsigned int World::CalculateTotalChunkVertices()
{
	unsigned int totalVerts = 0;

	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		totalVerts += static_cast<unsigned int>( chunk->m_vertices.size() );
	}

	return totalVerts;
}

//-----------------------------------------------------------------------------------------------
unsigned int World::CalculateTotalChunkIndices()
{
	unsigned int totalIndices = 0;

	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		totalIndices += static_cast<unsigned int>( chunk->m_indices.size() );
	}

	return totalIndices;
}
