#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Framework/App.hpp"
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
#include "Engine/Renderer/ShadowMap.hpp"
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
		//m_chunk->InitializeLighting();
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
		//m_chunk->InitializeLighting();
		//m_chunk->CreateBlocks();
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
	m_chunkNormalTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/SpriteSheet_Dokucraft_Normal_32px.jpg" );
	m_chunkMetalTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/SpriteSheet_Dokucraft_Metallic_32px.jpg" );
	m_chunkRoughTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/SpriteSheet_Dokucraft_Roughness_32px.jpg" );
	m_chunkAmbOclTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/SpriteSheet_Dokucraft_AO_32px.jpg" );

	g_engine->m_render->BindTexture( m_chunkNormalTexture, 1 );
	g_engine->m_render->BindTexture( m_chunkMetalTexture, 2 );
	g_engine->m_render->BindTexture( m_chunkRoughTexture, 3 );
	g_engine->m_render->BindTexture( m_chunkAmbOclTexture, 4 );

	//m_player = new Player( Vec3( -30.f, -50.f, 150.f ), EulerAngles( 45.f, 45.f, 0.f ) );
	//m_player = new Player( Vec3( 180.f, 3.f, 90.f ), EulerAngles( 45.f, 45.f, 0.f ) );
	m_player = new Player( Vec3( -90.f, -280.f, 100.f ), EulerAngles( 45.f, 45.f, 0.f ) );
	g_game->m_worldCamera->SetPosition( m_player->m_position );
	g_game->m_worldCamera->SetOrientation( m_player->m_orientation );

	m_activeChunks.reserve( MAX_ACTIVE_CHUNKS );

	m_worldClock = new Clock( Clock::GetSystemClock() );

	m_shadowCamera = new Camera();
	m_shadowMap = g_engine->m_render->CreateShadowMap( 2048, 2048 );
}

//-----------------------------------------------------------------------------------------------
World::~World()
{
	delete m_worldClock;
	m_worldClock = nullptr;

	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		delete chunk;
		chunk = nullptr;
	}
}

//-----------------------------------------------------------------------------------------------
void World::Update( float deltaSeconds )
{	
	// Set Time Scale
	float acceleration = 1.0f;
	if( g_engine->m_input->IsKeyDown( 'Y' ) )
	{
		acceleration = 100.0f;
	}
	float worldTimeScale = acceleration * WORLD_TIME_SCALE / ( 60.0f * 60.0f * 24.0f );
	m_worldClock->SetTimeScale( worldTimeScale );

	// Update Chunks
	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		if( chunk->m_state == ChunkState::IDLE )
		{
			chunk->Update();
		}
	}

	CheckForDirtyChunks();
	if( g_game->m_updateChunks )
	{
		// Only do one of these per frame
		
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
			// If there is a dirty chunk regenerate it
			DeactivateChunk( currentChunkCoord );
		}
	}

	ActivateCompletedChunks();
	m_player->Update( deltaSeconds );
	ProcessDirtyLighting();

	float timeOfDay = GetTimeOfDay();
	float dayPercent = 0.f;

	if( timeOfDay >= 0.25f && timeOfDay < 0.375f )
	{
		dayPercent = RangeMapClamped( timeOfDay, 0.25f, 0.375f, 0.0f, 1.0f );
	}
	else if( timeOfDay >= 0.375f && timeOfDay <= 0.625f )
	{
		dayPercent = 1.0f;
	}
	else if( timeOfDay > 0.625f && timeOfDay <= 0.75f )
	{
		dayPercent = RangeMapClamped( timeOfDay, 0.625f, 0.75f, 1.0f, 0.0f );
	}

	float sunAngle = ( timeOfDay - 0.25f ) * 360.f;
	float sunCos = CosDegrees( sunAngle );
	float sunSin = SinDegrees( sunAngle );
	Vec3 sunDirection = Vec3( sunCos, -0.55f, sunSin ).GetNormalized();

	g_app->m_clearColor = Rgba8::InterpolateValues( NIGHT_COLOR, DAY_COLOR, dayPercent );
	Rgba8 fogColor = Rgba8::InterpolateValues( NIGHT_FOG_COLOR, DAY_FOG_COLOR, dayPercent );
	Rgba8 sunColor = Rgba8::InterpolateValues( NIGHT_COLOR, SUN_DAY_COLOR, dayPercent );

	Vec4 skyColor = Vec4( g_app->m_clearColor );
	Vec4 dayColor = Vec4( fogColor );
	Vec3 sunPosition = m_player->m_position + ( sunDirection * CHUNK_ACTIVATION_RANGE * 2.f );

	m_sunVerts.clear();
	AddVertsForCube( m_sunVerts, AABB3( -SUN_DIMENSION, -SUN_DIMENSION, -SUN_DIMENSION, 
					 SUN_DIMENSION, SUN_DIMENSION, SUN_DIMENSION ), sunColor );
	Mat44 translationMatrix = Mat44::MakeTranslation3D( sunPosition );
	TransformVertexArray3D( m_sunVerts, translationMatrix );

	SetWorldConstants( g_game->m_worldCamera->GetPosition(), dayColor, skyColor, sunDirection );
	UpdateShadowCamera( sunDirection, m_player->m_position );
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
	RenderShadowMap();
	g_engine->m_render->BindShadowMapTexture( m_shadowMap, 5 );

	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		Vec3 cameraForward = m_player->m_orientation.GetForwardDir_IFwd_JLeft_KUp().GetNormalized();

		Vec3 chunkMins = chunk->m_bounds.m_mins;
		Vec3 positionToChunkMins = ( chunkMins - m_player->m_position ).GetNormalized();
		float fwdDotToChunkMins = DotProduct3D( cameraForward, positionToChunkMins );

		Vec3 chunkMaxs = chunk->m_bounds.m_maxs;
		Vec3 positionToChunkMaxs = ( chunkMaxs - m_player->m_position ).GetNormalized();
		float fwdDotToChunkMaxs = DotProduct3D( cameraForward, positionToChunkMaxs );

		if( fwdDotToChunkMins >= 0.f || fwdDotToChunkMaxs >= 0.f )
		{
			chunk->Render();
		}
	}

	m_player->Render();
	g_engine->m_render->DrawVertexArray( m_sunVerts );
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
		//newChunk->InitializeLighting();
		newChunk->CreateBlocks();
	}
	else
	{
		newChunk->GenerateBlocks();
		//newChunk->InitializeLighting();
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

	//std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", chunkCoord.x, chunkCoord.y );
	//if( FileExists( fileName ) )
	//{
	//	LoadChunkJob* newChunkJob = new LoadChunkJob( newChunk );
	//	g_engine->m_jobSys->AddJob( newChunkJob );
	//}
	//else
	//{
		GenerateChunkJob* newChunkJob = new GenerateChunkJob( newChunk );
		newChunkJob->m_chunk = newChunk;
		g_engine->m_jobSys->AddJob( newChunkJob );
	//}
}

//-----------------------------------------------------------------------------------------------
void World::ActivateCompletedChunks()
{
	int chunksActivated = 0;

	while( true && chunksActivated < 1 )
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

		completedChunk->InitializeLighting();
		//completedChunk->CreateBlocks();

		//// Copy Vertex data to the GPU
		//unsigned int numVertices = static_cast<unsigned int>( completedChunk->m_vertices.size() );
		//unsigned int numIndices = static_cast<unsigned int>( completedChunk->m_indices.size() );
		//g_engine->m_render->CopyCPUToGPU( completedChunk->m_vertices.data(), numVertices * sizeof( Vertex ), completedChunk->m_vbo );
		//g_engine->m_render->CopyCPUToGPU( completedChunk->m_indices.data(), numIndices * sizeof( unsigned int ), completedChunk->m_ibo );

		AddDebugForChunk( completedChunk->m_coords );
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
		while( g_engine->m_jobSys->HasPendingJobs() ||
			g_engine->m_jobSys->HasExecutingJobs() )
		{
		}

		ActivateCompletedChunks();
	}

	for( auto& [coord, chunk] : m_activeChunks )
	{
		if( !chunk )
		{
			continue;
		}

		if( chunk->m_needsSaving && g_game->m_saveChunks )
		{
			chunk->SaveChunk();
		}

		delete chunk;
		chunk = nullptr;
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

//-----------------------------------------------------------------------------------------------
void World::ProcessDirtyLighting()
{
	while( !m_dirtyBlocks.empty() )
	{
		ProcessNextDirtyLightBlock();
	}
}

//-----------------------------------------------------------------------------------------------
void World::ProcessNextDirtyLightBlock()
{
	BlockIterator blockIter = m_dirtyBlocks.front();
	m_dirtyBlocks.pop_front();

	// Check if the block iter is valid
	if( !blockIter.IsValid() )
	{
		return;
	}
	Block* block = blockIter.GetBlock();
	BlockDefinition blockDef = BlockDefinition::GetBlockDefFromType( block->m_type );

	// Get Neighbors
	BlockIterator northNeighbor = blockIter.GetNorthNeighbor();
	BlockIterator eastNeighbor = blockIter.GetEastNeighbor();
	BlockIterator southNeighbor = blockIter.GetSouthNeighbor();
	BlockIterator westNeighbor = blockIter.GetWestNeighbor();
	BlockIterator aboveNeighbor = blockIter.GetAboveNeighbor();
	BlockIterator belowNeighbor = blockIter.GetBelowNeighbor();

	// Compute Light Value
	unsigned int outdoorLightValue = block->GetIsSky() ? 15 : 0;
	unsigned int indoorLightValue = blockDef.GetIndoorLighting();

	if( northNeighbor.IsValid() )
	{
		unsigned int northOutdoorLight = northNeighbor.GetBlock()->GetOutdoorLighting();
		if( outdoorLightValue < northOutdoorLight )
		{
			outdoorLightValue = northOutdoorLight - 1;
		}
		unsigned int northIndoorLight = northNeighbor.GetBlock()->GetIndoorLighting();
		if( indoorLightValue < northIndoorLight )
		{
			indoorLightValue = northIndoorLight -1;
		}
	}
	if( eastNeighbor.IsValid() )
	{
		unsigned int eastOutdoorLight = eastNeighbor.GetBlock()->GetOutdoorLighting();
		if( outdoorLightValue < eastOutdoorLight )
		{
			outdoorLightValue = eastOutdoorLight - 1;
		}
		unsigned int eastIndoorLight = eastNeighbor.GetBlock()->GetIndoorLighting();
		if( indoorLightValue < eastIndoorLight )
		{
			indoorLightValue = eastIndoorLight - 1;
		}
	}
	if( southNeighbor.IsValid() )
	{
		unsigned int southOutdoorLight = southNeighbor.GetBlock()->GetOutdoorLighting();
		if( outdoorLightValue < southOutdoorLight )
		{
			outdoorLightValue = southOutdoorLight - 1;
		}
		unsigned int southIndoorLight = southNeighbor.GetBlock()->GetIndoorLighting();
		if( indoorLightValue < southIndoorLight )
		{
			indoorLightValue = southIndoorLight - 1;
		}
	}
	if( westNeighbor.IsValid() )
	{
		unsigned int westOutdoorLight = westNeighbor.GetBlock()->GetOutdoorLighting();
		if( outdoorLightValue < westOutdoorLight )
		{
			outdoorLightValue = westOutdoorLight - 1;
		}
		unsigned int westIndoorLight = westNeighbor.GetBlock()->GetIndoorLighting();
		if( indoorLightValue < westIndoorLight )
		{
			indoorLightValue = westIndoorLight - 1;
		}
	}
	if( aboveNeighbor.IsValid() )
	{
		unsigned int aboveOutdoorLight = aboveNeighbor.GetBlock()->GetOutdoorLighting();
		if( outdoorLightValue < aboveOutdoorLight )
		{
			outdoorLightValue = aboveOutdoorLight - 1;
		}
		unsigned int aboveIndoorLight = aboveNeighbor.GetBlock()->GetIndoorLighting();
		if( indoorLightValue < aboveIndoorLight )
		{
			indoorLightValue = aboveIndoorLight - 1;
		}
	}
	if( belowNeighbor.IsValid() )
	{
		unsigned int belowOutdoorLight = belowNeighbor.GetBlock()->GetOutdoorLighting();
		if( outdoorLightValue < belowOutdoorLight )
		{
			outdoorLightValue = belowOutdoorLight - 1;
		}
		unsigned int belowIndoorLight = belowNeighbor.GetBlock()->GetIndoorLighting();
		if( indoorLightValue < belowIndoorLight )
		{
			indoorLightValue = belowIndoorLight - 1;
		}
	}

	// Mark this block as clean and add neighbors to cue, if necessary
	unsigned int oldOutdoorValue = block->GetOutdoorLighting();
	unsigned int oldIndoorValue = block->GetIndoorLighting();

	block->SetIsLightDirty( false );
	if( outdoorLightValue != oldOutdoorValue || indoorLightValue != oldIndoorValue )
	{
		MarkLightingDirtyIfNotOpaque( northNeighbor );
		MarkLightingDirtyIfNotOpaque( eastNeighbor );
		MarkLightingDirtyIfNotOpaque( southNeighbor );
		MarkLightingDirtyIfNotOpaque( westNeighbor );
		MarkLightingDirtyIfNotOpaque( aboveNeighbor );
		MarkLightingDirtyIfNotOpaque( belowNeighbor );
	}

	block->SetOutdoorLighting( outdoorLightValue );
	block->SetIndoorLighting( indoorLightValue );
	
	if( blockIter.IsValid() )
	{
		blockIter.m_chunk->m_isDirty = true;
		blockIter.m_chunk->m_canRender = true;
	}
}

//-----------------------------------------------------------------------------------------------
void World::MarkLightingDirty( BlockIterator blockIter )
{
	if( !blockIter.IsValid() )
	{
		return;
	}

	Block* block = blockIter.GetBlock();
	if( block->GetIsLightDirty() )
	{
		return;
	}

	m_dirtyBlocks.push_back( blockIter );
	block->SetIsLightDirty( true );
}

//-----------------------------------------------------------------------------------------------
void World::UndirtyAllBlocksInChunk( Chunk* chunk )
{
	auto iter = m_dirtyBlocks.begin();
	while( iter != m_dirtyBlocks.end() )
	{
		if( iter->m_chunk == chunk )
		{
			iter = m_dirtyBlocks.erase( iter );
		}
		else
		{
			iter++;
		}
	}
}

//-----------------------------------------------------------------------------------------------
void World::MarkLightingDirtyIfNotOpaque( BlockIterator blockIter )
{
	if( !blockIter.IsValid() )
	{
		return;
	}

	Block* block = blockIter.GetBlock();
	if( block->GetIsLightDirty() )
	{
		return;
	}

	if( !block->GetIsFullOpaque() )
	{
		m_dirtyBlocks.push_back( blockIter );
		block->SetIsLightDirty( true );
	}
}

//-----------------------------------------------------------------------------------------------
GameRaycastResult World::RaycastVsWorld( Vec3 const& rayStartPos, Vec3 const& rayFwdNormal, float rayMaxLength )
{
	GameRaycastResult raycast;
	raycast.m_rayStartPos = rayStartPos;
	raycast.m_rayFwdNormal = rayFwdNormal;
	raycast.m_rayMaxLength = rayMaxLength;

	// Direction should be normalized so distance represents world units.
	if( IsPointInSolid( IntVec3( RoundDownToInt( rayStartPos.x ),	RoundDownToInt( rayStartPos.y ), RoundDownToInt( rayStartPos.z ) ) ) )
	{
		raycast.m_didImpact = true;
		raycast.m_implactDist = 0.f;
		raycast.m_impactPos = rayStartPos;
		raycast.m_impactNormal = rayFwdNormal * -1.f;
		return raycast;
	}

	// Starting voxel
	int tileX = RoundDownToInt( rayStartPos.x );
	int tileY = RoundDownToInt( rayStartPos.y );
	int tileZ = RoundDownToInt( rayStartPos.z );

	// X traversal
	int tileStepDirectionX = ( rayFwdNormal.x < 0.f ) ? -1 : 1;
	float fwdDistPerXCrossing = ( rayFwdNormal.x != 0.f ) ? 1.f / fabsf( rayFwdNormal.x ) : FLT_MAX;
	float xAtFirstXCrossing = static_cast<float>( tileX + ( tileStepDirectionX + 1 ) / 2 );
	float fwdDistAtNextXCrossing = fabsf( xAtFirstXCrossing - rayStartPos.x ) * fwdDistPerXCrossing;

	// Y traversal
	int tileStepDirectionY = ( rayFwdNormal.y < 0.f ) ? -1 : 1;
	float fwdDistPerYCrossing = ( rayFwdNormal.y != 0.f ) ? 1.f / fabsf( rayFwdNormal.y ) : FLT_MAX;
	float yAtFirstYCrossing = static_cast<float>( tileY + ( tileStepDirectionY + 1 ) / 2 );
	float fwdDistAtNextYCrossing = fabsf( yAtFirstYCrossing - rayStartPos.y ) * fwdDistPerYCrossing;

	// Z traversal
	int tileStepDirectionZ = ( rayFwdNormal.z < 0.f ) ? -1 : 1;
	float fwdDistPerZCrossing = ( rayFwdNormal.z != 0.f ) ? 1.f / fabsf( rayFwdNormal.z ) : FLT_MAX;
	float zAtFirstZCrossing = static_cast<float>( tileZ + ( tileStepDirectionZ + 1 ) / 2 );
	float fwdDistAtNextZCrossing = fabsf( zAtFirstZCrossing - rayStartPos.z ) * fwdDistPerZCrossing;

	// Traverse voxels
	while( true )
	{
		float fwdDistAtNextCrossing = fwdDistAtNextXCrossing;

		if( fwdDistAtNextYCrossing < fwdDistAtNextCrossing )
		{
			fwdDistAtNextCrossing = fwdDistAtNextYCrossing;
		}

		if( fwdDistAtNextZCrossing < fwdDistAtNextCrossing )
		{
			fwdDistAtNextCrossing = fwdDistAtNextZCrossing;
		}

		if( fwdDistAtNextCrossing >= rayMaxLength )
		{
			raycast.m_didImpact = false;
			raycast.m_implactDist = rayMaxLength;
			raycast.m_impactPos = rayStartPos + rayFwdNormal * rayMaxLength;
			return raycast;
		}

		Vec3 impactNormal = Vec3();

		// X crossing
		if( fwdDistAtNextXCrossing <= fwdDistAtNextYCrossing &&
			fwdDistAtNextXCrossing <= fwdDistAtNextZCrossing )
		{
			tileX += tileStepDirectionX;
			impactNormal = Vec3( static_cast<float>( -tileStepDirectionX ), 0.f, 0.f );
			fwdDistAtNextXCrossing += fwdDistPerXCrossing;
		}
		// Y crossing
		else if( fwdDistAtNextYCrossing <= fwdDistAtNextZCrossing )
		{
			tileY += tileStepDirectionY;
			impactNormal = Vec3( 0.f, static_cast<float>( -tileStepDirectionY ), 0.f );
			fwdDistAtNextYCrossing += fwdDistPerYCrossing;
		}
		// Z crossing
		else
		{
			tileZ += tileStepDirectionZ;
			impactNormal = Vec3( 0.f, 0.f, static_cast<float>( -tileStepDirectionZ ) );
			fwdDistAtNextZCrossing += fwdDistPerZCrossing;
		}

		// Check the voxel we just entered
		IntVec3 globalCoords = IntVec3( tileX, tileY, tileZ );
		if( IsPointInSolid( globalCoords ) )
		{
			raycast.m_didImpact = true;
			raycast.m_implactDist = fwdDistAtNextCrossing;
			raycast.m_impactPos = rayStartPos + rayFwdNormal * fwdDistAtNextCrossing;
			raycast.m_impactNormal = impactNormal;

			IntVec3 chunkCoords = GetChunkCoords( globalCoords );
			IntVec3 localCoords = GlobalCoordsToLocalCoords( globalCoords );
			int index = LocalCoordsToIndex( localCoords );

			Chunk* chunk = m_activeChunks[ chunkCoords ];
			BlockIterator blockIter = BlockIterator( chunk, index );
			raycast.m_blockIter = blockIter;

			return raycast;
		}
	}
}

//-----------------------------------------------------------------------------------------------
void World::RaycastVsWorld( GameRaycastResult& raycast )
{
	Vec3 rayStartPos = raycast.m_rayStartPos;
	Vec3 rayFwdNormal = raycast.m_rayFwdNormal;
	float rayMaxLength = raycast.m_rayMaxLength;

	// Direction should be normalized so distance represents world units.
	if( IsPointInSolid( IntVec3( RoundDownToInt( rayStartPos.x ), RoundDownToInt( rayStartPos.y ), RoundDownToInt( rayStartPos.z ) ) ) )
	{
		raycast.m_didImpact = true;
		raycast.m_implactDist = 0.f;
		raycast.m_impactPos = rayStartPos;
		raycast.m_impactNormal = rayFwdNormal * -1.f;
		return;
	}

	// Starting voxel
	int tileX = RoundDownToInt( rayStartPos.x );
	int tileY = RoundDownToInt( rayStartPos.y );
	int tileZ = RoundDownToInt( rayStartPos.z );

	// X traversal
	int tileStepDirectionX = ( rayFwdNormal.x < 0.f ) ? -1 : 1;
	float fwdDistPerXCrossing = ( rayFwdNormal.x != 0.f ) ? 1.f / fabsf( rayFwdNormal.x ) : FLT_MAX;
	float xAtFirstXCrossing = static_cast<float>( tileX + ( tileStepDirectionX + 1 ) / 2 );
	float fwdDistAtNextXCrossing = fabsf( xAtFirstXCrossing - rayStartPos.x ) * fwdDistPerXCrossing;

	// Y traversal
	int tileStepDirectionY = ( rayFwdNormal.y < 0.f ) ? -1 : 1;
	float fwdDistPerYCrossing = ( rayFwdNormal.y != 0.f ) ? 1.f / fabsf( rayFwdNormal.y ) : FLT_MAX;
	float yAtFirstYCrossing = static_cast<float>( tileY + ( tileStepDirectionY + 1 ) / 2 );
	float fwdDistAtNextYCrossing = fabsf( yAtFirstYCrossing - rayStartPos.y ) * fwdDistPerYCrossing;

	// Z traversal
	int tileStepDirectionZ = ( rayFwdNormal.z < 0.f ) ? -1 : 1;
	float fwdDistPerZCrossing = ( rayFwdNormal.z != 0.f ) ? 1.f / fabsf( rayFwdNormal.z ) : FLT_MAX;
	float zAtFirstZCrossing = static_cast<float>( tileZ + ( tileStepDirectionZ + 1 ) / 2 );
	float fwdDistAtNextZCrossing = fabsf( zAtFirstZCrossing - rayStartPos.z ) * fwdDistPerZCrossing;

	// Traverse voxels
	while( true )
	{
		float fwdDistAtNextCrossing = fwdDistAtNextXCrossing;

		if( fwdDistAtNextYCrossing < fwdDistAtNextCrossing )
		{
			fwdDistAtNextCrossing = fwdDistAtNextYCrossing;
		}

		if( fwdDistAtNextZCrossing < fwdDistAtNextCrossing )
		{
			fwdDistAtNextCrossing = fwdDistAtNextZCrossing;
		}

		if( fwdDistAtNextCrossing >= rayMaxLength )
		{
			raycast.m_didImpact = false;
			raycast.m_implactDist = rayMaxLength;
			raycast.m_impactPos = rayStartPos + rayFwdNormal * rayMaxLength;
			return;
		}

		Vec3 impactNormal = Vec3();

		// X crossing
		if( fwdDistAtNextXCrossing <= fwdDistAtNextYCrossing &&
			fwdDistAtNextXCrossing <= fwdDistAtNextZCrossing )
		{
			tileX += tileStepDirectionX;
			impactNormal = Vec3( static_cast<float>( -tileStepDirectionX ), 0.f, 0.f );
			fwdDistAtNextXCrossing += fwdDistPerXCrossing;
		}
		// Y crossing
		else if( fwdDistAtNextYCrossing <= fwdDistAtNextZCrossing )
		{
			tileY += tileStepDirectionY;
			impactNormal = Vec3( 0.f, static_cast<float>( -tileStepDirectionY ), 0.f );
			fwdDistAtNextYCrossing += fwdDistPerYCrossing;
		}
		// Z crossing
		else
		{
			tileZ += tileStepDirectionZ;
			impactNormal = Vec3( 0.f, 0.f, static_cast<float>( -tileStepDirectionZ ) );
			fwdDistAtNextZCrossing += fwdDistPerZCrossing;
		}

		// Check the voxel we just entered
		IntVec3 globalCoords = IntVec3( tileX, tileY, tileZ );
		if( IsPointInSolid( globalCoords ) )
		{
			raycast.m_didImpact = true;
			raycast.m_implactDist = fwdDistAtNextCrossing;
			raycast.m_impactPos = rayStartPos + rayFwdNormal * fwdDistAtNextCrossing;
			raycast.m_impactNormal = impactNormal;

			IntVec3 chunkCoords = GetChunkCoords( globalCoords );
			IntVec3 localCoords = GlobalCoordsToLocalCoords( globalCoords );
			int index = LocalCoordsToIndex( localCoords );

			Chunk* chunk = m_activeChunks[ chunkCoords ];
			BlockIterator blockIter = BlockIterator( chunk, index );
			raycast.m_blockIter = blockIter;

			return;
		}
	}
}

//-----------------------------------------------------------------------------------------------
bool World::IsPointInSolid( IntVec3 const& globalCoords )
{
	if( globalCoords.z > CHUNK_SIZE_Z )
	{
		return false;
	}

	IntVec3 chunkCoords = GetChunkCoords( globalCoords );

	auto chunkIter = m_activeChunks.find( chunkCoords );
	if( chunkIter == m_activeChunks.end() )
	{
		return false;
	}

	IntVec3 localCoords = GlobalCoordsToLocalCoords( globalCoords );
	int index = LocalCoordsToIndex( localCoords );

	Chunk* chunk = chunkIter->second;
	BlockIterator blockIter = BlockIterator( chunk, index );

	if( !blockIter.IsValid() )
	{
		return false;
	}

	Block* block = blockIter.GetBlock();
	if( !block )
	{
		return false;
	}

	if( static_cast<int>( block->m_type ) >= static_cast<int>( BlockType::NUM_BLOCK_TYPES ) )
	{
		return false;
	}

	return blockIter.GetBlock()->GetIsSolid();
}

//-----------------------------------------------------------------------------------------------
void World::RenderShadowMap() const
{
	Mat44 worldToLightClipTransform = GetWorldToLightTransform();
	SetShadowConstants( worldToLightClipTransform );

	g_engine->m_render->BindTexture( nullptr, 5 );
	g_engine->m_render->BindShadowMap( m_shadowMap );
	float width = static_cast<float>( m_shadowMap->GetWidth() );
	float height = static_cast<float>( m_shadowMap->GetHeight() );
	g_engine->m_render->BeginCamera( *m_shadowCamera, Vec2(), width, height, false );

	Shader* shadowShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/Shadow", VertexType::VERTEX_PCU, false, false );
	g_engine->m_render->BindShader( shadowShader );
	g_engine->m_render->RenderSetup();
	g_engine->m_render->SetDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
	g_engine->m_render->SetRasterizerState( RasterizerMode::SOLID_CULL_NONE );

	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		Vec3 cameraForward = m_player->m_orientation.GetForwardDir_IFwd_JLeft_KUp().GetNormalized();

		Vec3 chunkMins = chunk->m_bounds.m_mins;
		Vec3 positionToChunkMins = ( chunkMins - m_player->m_position ).GetNormalized();
		float fwdDotToChunkMins = DotProduct3D( cameraForward, positionToChunkMins );

		Vec3 chunkMaxs = chunk->m_bounds.m_maxs;
		Vec3 positionToChunkMaxs = ( chunkMaxs - m_player->m_position ).GetNormalized();
		float fwdDotToChunkMaxs = DotProduct3D( cameraForward, positionToChunkMaxs );

		if( fwdDotToChunkMins >= 0.f || fwdDotToChunkMaxs >= 0.f )
		{
			chunk->RenderForShadow();
		}
	}

	g_engine->m_render->SetRasterizerState( RasterizerMode::SOLID_CULL_BACK );
	g_engine->m_render->BeginCamera( *g_game->m_worldCamera );
	g_engine->m_render->UnbindShadowMap();
}

//-----------------------------------------------------------------------------------------------
void World::UpdateShadowCamera( Vec3 const& sunDirection, Vec3 const& focusPoint )
{
	float shadowSize = 100.f;
	float shadowDistance = 200.f;

	Vec3 lightForward = -sunDirection.GetNormalized();
	EulerAngles lightOrientation = EulerAngles( lightForward, Vec3( 0.f, 0.f, 1.f ) );

	Vec3 lightPosition = focusPoint + ( sunDirection.GetNormalized() * shadowDistance );

	m_shadowCamera->SetOrthoView( Vec2( -shadowSize, -shadowSize ), Vec2( shadowSize, shadowSize ), 0.1f, shadowDistance * 2.f );
	m_shadowCamera->SetPositionAndOrientation( lightPosition, lightOrientation );

	m_shadowCamera->SetCameraToRenderTransform( Mat44::DirectXCameraToRenderMatrix );
}

//-----------------------------------------------------------------------------------------------
Mat44 World::GetWorldToLightTransform() const
{
	Mat44 worldToLight = m_shadowCamera->GetRenderToClipTransform() * 
						 m_shadowCamera->GetCameraToRenderTransform() *
						 m_shadowCamera->GetWorldToCameraTransform();

	return worldToLight;

}

//-----------------------------------------------------------------------------------------------
float World::GetTime()
{
	float time = static_cast<float>( m_worldClock->GetTotalSeconds() );
	return time;
}

//-----------------------------------------------------------------------------------------------
float World::GetTimeOfDay()
{
	float currentTime = GetTime();
	float timeOfDay = currentTime - floorf( currentTime );
	return timeOfDay;
}
