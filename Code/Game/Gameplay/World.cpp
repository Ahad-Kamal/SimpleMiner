#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "ThirdParty/SquirrelNoise/Noise/SmoothNoise.hpp"
#include "ThirdParty/SquirrelNoise/Noise/RawNoise.hpp"
#include <cmath>
#include "Engine/Core/Time.hpp"



//-----------------------------------------------------------------------------------------------
World::World()
{
	m_chunkTexture = &g_terrainSpriteSheet->GetTexture();

	m_debugVertices.reserve( 465696 );
	m_debugIndices.reserve( 1016064 );
	m_debugVBO = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( 465696 ), sizeof( Vertex ) );
	m_debugIBO = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( 1016064 ) );

	unsigned int numVertices = static_cast<unsigned int>( m_debugVertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( m_debugIndices.size() );
	g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), numVertices * sizeof( Vertex ), m_debugVBO );
	g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), numIndices * sizeof( unsigned int ), m_debugIBO );

	m_player = new Player( Vec3( -50.f, -50.f, 150.f ), EulerAngles( 45.f, 45.f, 0.f ) );
	g_game->m_worldCamera->SetPosition( m_player->m_position );
	g_game->m_worldCamera->SetOrientation( m_player->m_orientation );

	m_chunks.reserve( MAX_ACTIVE_CHUNKS );
}

//-----------------------------------------------------------------------------------------------
World::~World()
{
	for( auto& [ coord, chunk ] : m_chunks )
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
	double beginTime = GetCurrentTimeSeconds();

	for( auto& [ coord, chunk ] : m_chunks )
	{
		chunk->Update();
	}

	// Activate new chunk, if able
	IntVec2 currentChunkCoord = GetChunkCoords( IntVec3( m_player->m_position ) );
	if( m_chunks.size() < MAX_ACTIVE_CHUNKS /*&& !g_game->m_deactivateAll*/ )
	{
		IntVec2 nearestCoord = GetNextNearestCoord( currentChunkCoord );

		if( nearestCoord != currentChunkCoord || m_chunks.empty() )
		{
			ActivateChunk( nearestCoord );
			//AddCanidateChunks( nearestCoord );
		}
	}
	else
	{
		//DeactivateChunk( currentChunkCoord );
	}

	m_player->Update( deltaSeconds );
	double endTime = GetCurrentTimeSeconds();
	DebuggerPrintf( "%f\n", endTime - beginTime );
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
	for( auto& [ coord, chunk ] : m_chunks )
	{
		if( chunk->m_isActivated )
		{
			chunk->Render();
		}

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
	if( m_chunks.find( chunkCoord ) != m_chunks.end() )
	{
		m_chunks.at( chunkCoord )->m_isActivated = true;
		return;
	}

	Chunk* newChunk = new Chunk( chunkCoord, this );
	m_chunks.emplace( newChunk->m_coords, newChunk );
	m_activeChunks.emplace( newChunk->m_coords, newChunk );

	GenerateBlocksForChunk( newChunk );
	newChunk->CreateBlocks();
	AddDebugForChunk( chunkCoord );

	unsigned int numVertices = static_cast<unsigned int>( m_debugVertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( m_debugIndices.size() );
	g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), numVertices * sizeof( Vertex ), m_debugVBO );
	g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), numIndices * sizeof( unsigned int ), m_debugIBO );
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateChunk( IntVec2 chunkCoord )
{
	IntVec2 farthestCoord;
	int farthestDist = CHUNK_DEACTIVATION_RANGE;

	for( auto& [coord, chunk] : m_activeChunks )
	{
		int distanceSqrd = GetDistanceSquared2D( chunkCoord, coord );
		if( distanceSqrd > farthestDist )
		{
			if( m_activeChunks.find( coord ) == m_activeChunks.end() )
			{
				farthestCoord = coord;
				farthestDist = distanceSqrd;
			}
		}
	}	

	if( farthestCoord == IntVec2() )
	{
		return;
	}

	m_chunks.at( farthestCoord )->m_isActivated = false;
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateAllChunks()
{
	for( auto& [coord, chunk] : m_chunks )
	{
		chunk->m_isActivated = false;
	}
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
	IntVec2 nearestCoord;
	int nearestDist = CHUNK_ACTIVATION_RANGE;

	/*for( auto& [coord, chunk] : m_chunks )
	{
		int distanceSqrd = GetDistanceSquared2D( currentCoord, coord );

		if( distanceSqrd < nearestDist )
		{
			nearestCoord = coord;
			nearestDist = distanceSqrd;
		}
	}*/

	int minX = currentCoord.x - CHUNK_ACTIVATION_RADIUS_X;
	int maxX = currentCoord.x + CHUNK_ACTIVATION_RADIUS_X;
	int minY = currentCoord.y - CHUNK_ACTIVATION_RADIUS_Y;
	int maxY = currentCoord.y + CHUNK_ACTIVATION_RADIUS_Y;

	for( int yCoord = minY; yCoord < maxY; yCoord++ )
	{
		for( int xCoord = minX; xCoord < maxX; xCoord++ )
		{
			IntVec2 coord = IntVec2( xCoord, yCoord );
			int distanceSqrd = GetTaxicabDistance2D( currentCoord, coord );

			if( distanceSqrd < nearestDist )
			{
				if( m_chunks.find( coord ) == m_chunks.end() )
				{
					nearestCoord = coord;
					nearestDist = distanceSqrd;
				}

			}
		}
	}

	return nearestCoord;

	/*if( m_canidateChunks.empty() )
	{
		return currentCoord;
	}

	IntVec2 nearestCoord;
	int nearestDist = INT_MAX;

	for( IntVec2 candidateCoord : m_canidateChunks )
	{
		int distanceSqrd = GetDistanceSquared2D( currentCoord, candidateCoord );
		
		if( distanceSqrd < nearestDist )
		{
			nearestCoord = candidateCoord;
			nearestDist = distanceSqrd;
		}
	}

	return nearestCoord;*/
}

//-----------------------------------------------------------------------------------------------
void World::AddCanidateChunks( IntVec2 coord )
{
	m_canidateChunks.erase( coord );
	IntVec2 northNeighbor = IntVec2( coord.x, coord.y + 1 );
	IntVec2 eastNeighbor = IntVec2( coord.x + 1, coord.y );
	IntVec2 southNeighbor = IntVec2( coord.x, coord.y - 1 );
	IntVec2 westNeighbor = IntVec2( coord.x - 1, coord.y );

	bool northEmpty = m_chunks.find( northNeighbor ) == m_chunks.end();
	if( northEmpty )
	{
		m_canidateChunks.insert( northNeighbor );
	}

	bool eastEmpty = m_chunks.find( eastNeighbor ) == m_chunks.end();
	if( eastEmpty )
	{
		m_canidateChunks.insert( eastNeighbor );
	}

	bool southEmpty = m_chunks.find( southNeighbor ) == m_chunks.end();
	if( southEmpty )
	{
		m_canidateChunks.insert( southNeighbor );
	}

	bool westEmpty = m_chunks.find( westNeighbor ) == m_chunks.end();
	if( westEmpty )
	{
		m_canidateChunks.insert( westNeighbor );
	}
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
}

//-----------------------------------------------------------------------------------------------
unsigned int World::CalculateTotalChunkVertices()
{
	unsigned int totalVerts = 0;

	for( auto& [ coord, chunk ] : m_chunks )
	{
		totalVerts += static_cast<unsigned int>( chunk->m_vertices.size() );
	}

	return totalVerts;
}

//-----------------------------------------------------------------------------------------------
unsigned int World::CalculateTotalChunkIndices()
{
	unsigned int totalIndices = 0;

	for( auto& [ coord, chunk ] : m_chunks )
	{
		totalIndices += static_cast<unsigned int>( chunk->m_indices.size() );
	}

	return totalIndices;
}
