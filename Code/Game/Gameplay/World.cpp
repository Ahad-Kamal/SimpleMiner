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
class GenerateChunkJob : public Job
{
public:
	GenerateChunkJob() = default;
	virtual void Execute() override
	{
		m_chunk->GenerateBlocks();
		m_chunk->CreateBlocks();
	}

	Chunk* m_chunk;
};

//-----------------------------------------------------------------------------------------------
World::World()
{
	g_game->m_world = this;
	m_chunkTexture = &g_terrainSpriteSheet->GetTexture();

	m_debugVertices.reserve( DEBUG_VERTEX_RESERVE_SIZE );
	m_debugIndices.reserve( DEBUG_INDEX_RESERVE_SIZE );
	m_debugVBO = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( DEBUG_VERTEX_RESERVE_SIZE ), sizeof( Vertex ) );
	m_debugIBO = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( DEBUG_INDEX_RESERVE_SIZE ) );

	unsigned int numVertices = static_cast<unsigned int>( m_debugVertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( m_debugIndices.size() );
	g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), numVertices * sizeof( Vertex ), m_debugVBO );
	g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), numIndices * sizeof( unsigned int ), m_debugIBO );

	m_player = new Player( Vec3( -30.f, -50.f, 100.f ), EulerAngles( 45.f, 45.f, 0.f ) );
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

	delete m_debugVBO;
	m_debugVBO = nullptr;

	delete m_debugIBO;
	m_debugIBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void World::Update( float deltaSeconds )
{	
	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		chunk->Update();
	}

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
				ActivateCompletedChunks();
			}
		}
	}
	// Deactivate any chunks too far away
	else
	{
		DeactivateChunk( currentChunkCoord );
	}

	m_player->Update( deltaSeconds );
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
	for( auto& [ coord, chunk ] : m_activeChunks )
	{
		chunk->Render();

		if( g_game->m_debugDraw )
		{
			g_engine->m_render->RenderSetup();
			g_engine->m_render->DrawVertexArrayNoCopy( static_cast<unsigned int>( m_debugIndices.size() ), m_debugVBO, m_debugIBO );
		}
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
		newChunk->LoadChunk();
		newChunk->CreateBlocks();
	}
	else
	{
		GenerateChunkJob* newChunkJob = new GenerateChunkJob();
		newChunkJob->m_chunk = newChunk;
		g_engine->m_jobSys->AddJob( newChunkJob );
	}
}

//-----------------------------------------------------------------------------------------------
void World::ActivateCompletedChunks()
{
	while( true )
	{
		GenerateChunkJob* completedJob = static_cast<GenerateChunkJob*>( g_engine->m_jobSys->RetreiveNextCompletedJob() );
		if( !completedJob )
		{
			break;
		}

		Chunk* completedChunk = completedJob->m_chunk;

		unsigned int numVertices = static_cast<unsigned int>( completedChunk->m_vertices.size() );
		unsigned int numIndices = static_cast<unsigned int>( completedChunk->m_indices.size() );
		g_engine->m_render->CopyCPUToGPU( completedChunk->m_vertices.data(), numVertices * sizeof( Vertex ), completedChunk->m_vbo );
		g_engine->m_render->CopyCPUToGPU( completedChunk->m_indices.data(), numIndices * sizeof( unsigned int ), completedChunk->m_ibo );

		AddDebugForChunk( completedChunk->m_coords );
		completedChunk->m_canRender = true;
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
	if( chunkToDeactivate->m_needsSaving )
	{
		chunkToDeactivate->SaveChunk();
	}

	m_activeChunks.erase( farthestCoord );
	delete chunkToDeactivate;
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateChunk( Chunk* chunkToDeactivate )
{
	if( chunkToDeactivate->m_needsSaving )
	{
		chunkToDeactivate->SaveChunk();
	}

	delete chunkToDeactivate;
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateAllChunks()
{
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
	chunk->m_isDirty = false;
	chunk->m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void World::RegenerateChunk( Chunk* chunk )
{
	chunk->m_vertices.clear();
	chunk->m_indices.clear();
	chunk->CreateBlocks();
	chunk->m_isDirty = false;
	chunk->m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void World::GenerateBlocksForChunk( Chunk* chunk )
{
	// Derive deterministic seeds for each noise channel
	unsigned int terrainSeed = GAME_SEED;
	unsigned int humiditySeed = GAME_SEED + 1;
	unsigned int temperatureSeed = GAME_SEED + 2;
	unsigned int hillSeed = GAME_SEED + 3;
	unsigned int oceanSeed = GAME_SEED + 4;
	unsigned int dirtSeed = GAME_SEED + 5;

	// Allocate per-(x,y) maps
	int heightMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	int dirtDepthMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	float humidityMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	float temperatureMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];

	// Pass 1: compute surface & biome fields per (x,y) pillar
	for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	{
		for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
		{
			int globalX = ( chunk->m_coords.x * CHUNK_SIZE_X ) + indexX;
			int globalY = ( chunk->m_coords.y * CHUNK_SIZE_Y ) + indexY;

			float humidity = 0.5f + 0.5f * Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ), 
				HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, 
				DEFAULT_NOISE_OCTAVE_SCALE,	true, humiditySeed );

			float temperature = Get2dNoiseNegOneToOne( globalX, globalY, temperatureSeed ) * TEMPERATURE_RAW_NOISE_SCALE;
			temperature += 0.5f + 0.5f * Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ), 
				TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, 
				DEFAULT_NOISE_OCTAVE_SCALE,	true, temperatureSeed );

			float rawHill = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
				HILLINESS_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
				DEFAULT_NOISE_OCTAVE_SCALE, true, hillSeed );
			float hill = SmoothStep3( RangeMap( rawHill, -1.f, 1.f, 0.f, 1.f ) );

			float ocean = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
				OCEANESS_NOISE_SCALE, OCEANESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, 
				DEFAULT_NOISE_OCTAVE_SCALE, true, oceanSeed );

			float rawTerrain = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
				TERRAIN_NOISE_SCALE, TERRAIN_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
				DEFAULT_NOISE_OCTAVE_SCALE, true, terrainSeed );

			// Base terrain height with river/hill shaping
			float terrainHeightF = DEFAULT_TERRAIN_HEIGHT + ( hill * 
				RangeMap( fabsf( rawTerrain ), 0.f, 1.f, -RIVER_DEPTH, DEFAULT_TERRAIN_HEIGHT ) );

			// Ocean depressions
			if( ocean > OCEAN_START_THRESHOLD )
			{
				float oceanBlend = RangeMapClamped( ocean, OCEAN_START_THRESHOLD, OCEAN_END_THRESHOLD, 0.f, 1.f );
				terrainHeightF -= Interpolate( 0.f, OCEAN_DEPTH, oceanBlend );
			}

			// Dirt layer thickness driven by noise
			float dirtDepthPct = Get2dNoiseZeroToOne( globalX, globalY, dirtSeed );
			float dirtDepth = MIN_DIRT_OFFSET_Z + std::round( dirtDepthPct * ( MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z ) );

			int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
			humidityMapXY[ indexXY ] = humidity;
			temperatureMap[ indexXY ] = temperature;
			heightMapXY[ indexXY ] = static_cast<int>( floorf( terrainHeightF ) );
			dirtDepthMapXY[ indexXY ] = static_cast<int>( dirtDepth );
		}
	}

	// Pass 2: assign block types for every (x,y,z)
	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
			{
				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
				IntVec3 globalCoords = GetGlobalCoords( chunk->m_coords, localCoords );
				int index = LocalCoordsToIndex( localCoords );
				int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
				BlockType type = BlockType::AIR;
				Block& currentBlock = chunk->m_blocks[ index ];

				float humidity = humidityMapXY[ indexXY ];
				float temperature = temperatureMap[ indexXY ];
				int terrainHeight = heightMapXY[ indexXY ];
				int dirtDepth = dirtDepthMapXY[ indexXY ];

				// Temperature-driven ice ceiling depth
				int iceDepth = static_cast<int>( DEFAULT_TERRAIN_HEIGHT - floorf( RangeMapClamped( 
					temperature, ICE_TEMPERATURE_MAX, ICE_TEMPERATURE_MIN, ICE_DEPTH_MIN, ICE_DEPTH_MAX ) ) );

				// Water and ice between surface and sea level
				if( globalCoords.z > terrainHeight && globalCoords.z < SEA_LEVEL_Z )
				{
					type = BlockType::WATER;
					if( temperature < 0.38f && globalCoords.z > iceDepth )
					{
						type = BlockType::ICE;
					}

					currentBlock.m_type = type;
				}

				// Surface block (grass vs sand by humidity and elevation)
				if( globalCoords.z == terrainHeight )
				{
					type = BlockType::GRASS;
					if( humidity < MIN_SAND_HUMIDITY )
					{
						type = BlockType::SAND;
					}
					if( humidity < MAX_SAND_HUMIDITY && terrainHeight <= DEFAULT_TERRAIN_HEIGHT )
					{
						type = BlockType::SAND;
					}

					currentBlock.m_type = type;
				}

				// Subsurface: dirt or sand cap above stone/ores
				int dirtTopZ = terrainHeight - dirtDepth;
				int sandTopZ = terrainHeight - static_cast<int>( floorf( RangeMapClamped( 
					humidity, MIN_SAND_DEPTH_HUMIDITY, MAX_SAND_HUMIDITY, SAND_DEPTH_MIN, SAND_DEPTH_MAX ) ) );

				if( globalCoords.z < terrainHeight && globalCoords.z >= dirtTopZ )
				{
					type = BlockType::DIRT;
					if( globalCoords.z > sandTopZ )
					{
						type = BlockType::SAND;
					}

					currentBlock.m_type = type;
				}

				// Deep underground: special layers, lava/obsidian, ores, stone
				if( globalCoords.z < dirtTopZ )
				{
					if( globalCoords.z == OBSIDIAN_Z )
					{
						type = BlockType::OBSIDIAN;
					}
					else if( globalCoords.z == LAVA_Z )
					{
						type = BlockType::LAVA;
					}
					else
					{
						float oreNoise = Get3dNoiseZeroToOne( globalCoords.x, globalCoords.y, globalCoords.z );
						if( oreNoise < DIAMOND_CHANCE )
						{
							type = BlockType::DIAMOND;
						}
						else if( oreNoise < GOLD_CHANCE )
						{
							type = BlockType::GOLD;
						}
						else if( oreNoise < IRON_CHANCE )
						{
							type = BlockType::IRON;
						}
						else if( oreNoise < COAL_CHANCE )
						{
							type = BlockType::COAL;
						}
						else
						{
							type = BlockType::STONE;
						}
					}

					currentBlock.m_type = type;
				}
			}
		}
	}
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
	float globalCoordX = static_cast<float>( chunkCoord.x * 16 );
	float globalCoordY = static_cast<float>( chunkCoord.y * 16 );

	Vec3 bbLeft = Vec3( globalCoordX, globalCoordY, 0.f );
	Vec3 bbRight = Vec3( globalCoordX + 16.f, globalCoordY, 0.f );
	Vec3 btRight = Vec3( globalCoordX + 16.f, globalCoordY + 16.f, 0.f );
	Vec3 btLeft = Vec3( globalCoordX, globalCoordY + 16.f, 0.f );

	Vec3 tbLeft = Vec3( globalCoordX, globalCoordY, CHUNK_MAX_Z );
	Vec3 tbRight = Vec3( globalCoordX + 16.f, globalCoordY, CHUNK_MAX_Z );
	Vec3 ttRight = Vec3( globalCoordX + 16.f, globalCoordY + 16.f, CHUNK_MAX_Z );
	Vec3 ttLeft = Vec3( globalCoordX, globalCoordY + 16.f, CHUNK_MAX_Z );

	// Debug Chunk Bottom
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbLeft, bbRight, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbRight, btRight, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btRight, btLeft, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btLeft, bbLeft, 0.05f, 4 );

	// Debug Chunk Top
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, tbLeft, tbRight, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, tbRight, ttRight, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, ttRight, ttLeft, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, ttLeft, tbLeft, 0.05f, 4 );

	// Debug Chunk Sides
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbLeft, tbLeft, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbRight, tbRight, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btRight, ttRight, 0.05f, 4 );
	AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btLeft, ttLeft, 0.05f, 4 );

	unsigned int numDebugVertices = static_cast<unsigned int>( m_debugVertices.size() );
	unsigned int numDebugIndices = static_cast<unsigned int>( m_debugIndices.size() );
	g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), numDebugVertices * sizeof( Vertex ), m_debugVBO );
	g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), numDebugIndices * sizeof( unsigned int ), m_debugIBO );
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
