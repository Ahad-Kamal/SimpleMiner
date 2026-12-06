#pragma once
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/FloatRange.hpp"
#include "Engine/Math/Vec4.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Mat44.hpp"


//-----------------------------------------------------------------------------------------------
struct Vec2;
struct Rgba8;
class ConstantBuffer;

//-----------------------------------------------------------------------------------------------
struct WorldConstants
{
	Vec3 c_cameraPosition;
	float WORLD_EMPTY_PADDING;
	Vec3 c_sunDirection;
	float c_sunIntensity;
	Vec4 c_indoorLightColor;
	Vec4 c_outdoorLightColor;
	Vec4 c_skyColor;
	float c_minFogDistance;
	float c_maxFogDistance;
	float c_minFogPercent;
	float c_maxFogPercert;
};
static const int k_worldConstantSlot = 8;
extern ConstantBuffer* g_worldCBO;

//-----------------------------------------------------------------------------------------------
void CreateWorldCBO();
void DeleteWorldCBO();
void SetWorldConstants( Vec3 const& cameraPosition, Vec4 const& outdoorColor, Vec4 const& skyColor, Vec3 const& sunDirection );

//-----------------------------------------------------------------------------------------------
struct ShadowConstants
{
	Mat44 c_worldToLightClipTransform;
};
static const int k_shadowConstantSlot = 9;
extern ConstantBuffer* g_shadowCBO;

//-----------------------------------------------------------------------------------------------
void CreateShadowCBO();
void DeleteShadowCBO();
void SetShadowConstants( Mat44 const& worldToLightClipTransform );

//-----------------------------------------------------------------------------------------------
struct ChunkHeader
{
public:
	ChunkHeader();
	ChunkHeader( int formatVersion, int chunkSizeX, int chunkSizeY, int chunkSizeZ );

public:
	std::vector<uint8_t> m_buffer;

};

//-----------------------------------------------------------------------------------------------
struct ChunkRun
{
public:
	ChunkRun() = default;

public:
	std::vector<uint8_t> m_buffer;

	static const int RUN_LENGTH;
};

//-----------------------------------------------------------------------------------------------
enum GameState
{
	GAME_STATE_INVALID = -1,
	GAME_STATE_ATTRACT,
	GAME_STATE_PLAY
};

//-----------------------------------------------------------------------------------------------
struct GameRaycastResult : public RaycastResult3D
{
	BlockIterator m_blockIter;

	void operator=( RaycastResult3D const& raycastResult )
	{
		RaycastResult3D::operator=( raycastResult );
	}
};
typedef std::vector<GameRaycastResult> GameRaycasts;

//-----------------------------------------------------------------------------------------------
constexpr char FUNCTION_KEY_1 = 'p';
constexpr char FUNCTION_KEY_8 = 'w';
constexpr float WORLD_SIZE_X = 2.f;
constexpr float WORLD_SIZE_Y = 2.f;
constexpr float WORLD_SIZE_Z = 2.f;
constexpr float WORLD_VIEW_SIZE_X = 2.f;
constexpr float WORLD_VIEW_SIZE_Y = 2.f;
constexpr float SCREEN_SIZE_X = 1600.f;
constexpr float SCREEN_SIZE_Y = 800.f;
constexpr float WORLD_CENTER_X = WORLD_SIZE_X / 2.f;
constexpr float WORLD_CENTER_Y = WORLD_SIZE_Y / 2.f;
constexpr float WORLD_CENTER_Z = WORLD_SIZE_Z / 2.f;
constexpr float SCREEN_CENTER_X = SCREEN_SIZE_X / 2.f;
constexpr float SCREEN_CENTER_Y = SCREEN_SIZE_Y / 2.f;
constexpr float DEBUG_LINE_THICKNESS = 0.2f;

//-----------------------------------------------------------------------------------------------
constexpr float WORLD_TIME_SCALE = 1000.0f;
static const Rgba8 DAY_COLOR = Rgba8( 200, 230, 255 );
static const Rgba8 NIGHT_COLOR = Rgba8( 20, 20, 40 );
static const Rgba8 DAY_FOG_COLOR = Rgba8( 255, 255, 255 );
static const Rgba8 NIGHT_FOG_COLOR = Rgba8( 50, 50, 100 );
constexpr float SUN_DIMENSION = 10.f;
static const Rgba8 SUN_DAY_COLOR = Rgba8( 255, 255, 200 );

//-----------------------------------------------------------------------------------------------
constexpr float PLAYER_HEIGHT = 1.8f;
constexpr float PLAYER_WIDTH = 0.6f;
constexpr float PLAYER_HALF_WIDTH = PLAYER_WIDTH * 0.5f;
constexpr float PLAYER_EYE_HEIGHT = 1.65f;
constexpr float PLAYER_CENTER_HEIGHT = PLAYER_HEIGHT * 0.5f;
constexpr float PLAYER_JUMP_HEIGHT = 1.6f * 15.f;
constexpr float PLAYER_SPEED = 3.f;
constexpr float PLAYER_SPRINT_SPEED_MULTIPLIER = 3.f;
constexpr float PLAYER_MAX_SPEED = 10.f;
constexpr float ENTITY_DRAG = 9.f;
constexpr float ENTITY_COLLISION_SKIN = 0.01f;
constexpr float CAMERA_COLLISION_SKIN = 0.2f;
constexpr float GRAVITY = 9.8f;

//-----------------------------------------------------------------------------------------------
constexpr int CHUNK_BITS_X = 4;
constexpr int CHUNK_BITS_Y = 4;
constexpr int CHUNK_BITS_Z = 7;
constexpr int CHUNK_SIZE_X = 1 << CHUNK_BITS_X;
constexpr int CHUNK_SIZE_Y = 1 << CHUNK_BITS_Y;
constexpr int CHUNK_SIZE_Z = 1 << CHUNK_BITS_Z;
constexpr int CHUNK_MAX_X = CHUNK_SIZE_X - 1;
constexpr int CHUNK_MAX_Y = CHUNK_SIZE_Y - 1;
constexpr int CHUNK_MAX_Z = CHUNK_SIZE_Z - 1;
constexpr int CHUNK_MASK_X = CHUNK_MAX_X;
constexpr int CHUNK_MASK_Y = CHUNK_MAX_Y << CHUNK_BITS_X;
constexpr int CHUNK_MASK_Z = CHUNK_MAX_Z << ( CHUNK_BITS_X + CHUNK_BITS_Y );
constexpr int BLOCKS_PER_CHUNK = CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z;

constexpr int CHUNK_ACTIVATION_RANGE = 320;
constexpr int CHUNK_DEACTIVATION_RANGE = CHUNK_ACTIVATION_RANGE + CHUNK_SIZE_X + CHUNK_SIZE_Y;
constexpr int CHUNK_ACTIVATION_RADIUS_X = 1 + ( CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_X );
constexpr int CHUNK_ACTIVATION_RADIUS_Y = 1 + ( CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_Y );
//constexpr int MAX_ACTIVE_CHUNKS = ( 2 * CHUNK_ACTIVATION_RADIUS_X ) * ( 2 * CHUNK_ACTIVATION_RADIUS_Y );
constexpr int MAX_ACTIVE_CHUNKS = 1000;

constexpr int CHUNK_VERTEX_RESERVE_SIZE = 50000;
constexpr int CHUNK_INDEX_RESERVE_SIZE = 75000;
constexpr int DEBUG_VERTEX_RESERVE_SIZE = 1000000;
constexpr int DEBUG_INDEX_RESERVE_SIZE = 2000000;

// Old generation values
constexpr float RIVER_DEPTH = 8.0f;
constexpr float TERRAIN_NOISE_SCALE = 200.0f;
constexpr unsigned int TERRAIN_NOISE_OCTAVES = 5u;

//constexpr float HUMIDITY_NOISE_SCALE = 800.0f;
//constexpr unsigned int HUMIDITY_NOISE_OCTAVES = 4u;

constexpr float TEMPERATURE_RAW_NOISE_SCALE = 0.0075f;
//constexpr float TEMPERATURE_NOISE_SCALE = 400.0f;
//constexpr unsigned int TEMPERATURE_NOISE_OCTAVES = 4u;

constexpr float HILLINESS_NOISE_SCALE = 250.0f;
constexpr unsigned int HILLINESS_NOISE_OCTAVES = 4u;

constexpr float OCEAN_START_THRESHOLD = 0.0f;
constexpr float OCEAN_END_THRESHOLD = 0.5f;
constexpr float OCEAN_DEPTH = 30.0f;

constexpr float OCEANESS_NOISE_SCALE = 600.0f;
constexpr unsigned int OCEANESS_NOISE_OCTAVES = 3u;

constexpr int MIN_DIRT_OFFSET_Z = 3;
constexpr int MAX_DIRT_OFFSET_Z = 4;
constexpr float MIN_SAND_HUMIDITY = 0.4f;
constexpr float MAX_SAND_HUMIDITY = 0.7f;
constexpr int SEA_LEVEL_Z = CHUNK_SIZE_Z / 2;

constexpr float ICE_TEMPERATURE_MAX = 0.37f;
constexpr float ICE_TEMPERATURE_MIN = 0.0f;
constexpr float ICE_DEPTH_MIN = 0.0f;
constexpr float ICE_DEPTH_MAX = 8.0f;

constexpr float MIN_SAND_DEPTH_HUMIDITY = 0.4f;
constexpr float MAX_SAND_DEPTH_HUMIDITY = 0.0f;
constexpr float SAND_DEPTH_MIN = 0.0f;
constexpr float SAND_DEPTH_MAX = 6.0f;

// New generation values
constexpr unsigned int GAME_SEED = 0u;

constexpr float DEFAULT_OCTAVE_PERSISTANCE = 0.5f;
constexpr float DEFAULT_NOISE_OCTAVE_SCALE = 2.0f;
constexpr int SEA_LEVEL = 63;

constexpr float DENSITY_NOISE_SCALE = 64.f;
constexpr int DENSITY_NOISE_OCTAVES = 4;
constexpr int DENSITY_DEFAULT_TERRAIN_HEIGHT = CHUNK_SIZE_Z / 2;
constexpr float DENSITY_BIAS = 4.f / CHUNK_SIZE_Z ;

constexpr float CONTINENT_NOISE_SCALE = 1024.f;
constexpr int CONTINENT_NOISE_OCTAVES = 4;
constexpr float CONTINENT_DEFAULT_TERRAIN_HEIGHT = 64.f;

constexpr float EROSION_NOISE_SCALE = 256.f;
constexpr int EROSION_NOISE_OCTAVES = 4;
constexpr int EROSION_DEFAULT_TERRAIN_HEIGHT = CHUNK_SIZE_Z / 2;
constexpr float EROSION_SQUASHING = 4.f / CHUNK_SIZE_Z;

constexpr float PEAKS_AND_VALLEYS_NOISE_SCALE = 256.f;
constexpr int PEAKS_AND_VALLEYS_NOISE_OCTAVES = 4;
constexpr int PEAKS_AND_VALLEYS_DEFAULT_TERRAIN_HEIGHT = CHUNK_SIZE_Z / 8;
constexpr float PEAKS_AND_VALLEYS_SQUASHING = 1.f / CHUNK_SIZE_Z;

constexpr float TEMPERATURE_NOISE_SCALE = 256.f;
constexpr unsigned int TEMPERATURE_NOISE_OCTAVES = 2u;

constexpr float HUMIDITY_NOISE_SCALE = 256.f;
constexpr unsigned int HUMIDITY_NOISE_OCTAVES = 3u;

constexpr float COAL_CHANCE = 0.05f;
constexpr float IRON_CHANCE = 0.02f;
constexpr float GOLD_CHANCE = 0.005f;
constexpr float DIAMOND_CHANCE = 0.0001f;
constexpr int OBSIDIAN_Z = 1;
constexpr int LAVA_Z = 0;

// Lookup Ranges
constexpr float CONTINENT_LEVEL_0 = -0.455f;
constexpr float CONTINENT_LEVEL_1 = -0.19f;
constexpr float CONTINENT_LEVEL_2 = -0.11f;
constexpr float CONTINENT_LEVEL_3 = 0.03f;
constexpr float CONTINENT_LEVEL_4 = 0.3f;

constexpr float EROSION_LEVEL_0 = -0.78f;
constexpr float EROSION_LEVEL_1 = -0.375f;
constexpr float EROSION_LEVEL_2 = -0.2225f;
constexpr float EROSION_LEVEL_3 = 0.05f;
constexpr float EROSION_LEVEL_4 = 0.45f;
constexpr float EROSION_LEVEL_5 = 0.55f;

constexpr float PEAKS_AND_VALLEYS_LEVEL_0 = -0.85f;
constexpr float PEAKS_AND_VALLEYS_LEVEL_1 = -0.2f;
constexpr float PEAKS_AND_VALLEYS_LEVEL_2 = 0.2f;
constexpr float PEAKS_AND_VALLEYS_LEVEL_3 = 0.7f;

constexpr float TEMPERATURE_LEVEL_0 = -0.45f;
constexpr float TEMPERATURE_LEVEL_1 = -0.15f;
constexpr float TEMPERATURE_LEVEL_2 = 0.2f;
constexpr float TEMPERATURE_LEVEL_3 = 0.55f;

constexpr float HUMIDITY_LEVEL_0 = -0.35f;
constexpr float HUMIDITY_LEVEL_1 = -0.1f;
constexpr float HUMIDITY_LEVEL_2 = 0.1f;
constexpr float HUMIDITY_LEVEL_3 = 0.3f;

//-----------------------------------------------------------------------------------------------
extern SoundID audio_music;
extern SoundID audio_selectSound;
extern SoundID audio_testSound;

//-----------------------------------------------------------------------------------------------
void CreateSounds();

//-----------------------------------------------------------------------------------------------
int LocalCoordsToIndex( IntVec3 const& localCoords );
int LocalCoordsToIndex( int x, int y, int z );
int IndexToLocalX( int index );
int IndexToLocalY( int index );
int IndexToLocalZ( int index );
IntVec3 IndexToLocalCoords( int index );
int GlobalCoordsToIndex( IntVec3 const& globalCoords );
int GlobalCoordsToIndex( int x, int y, int z );
IntVec2 GetChunkCoords( IntVec3 const& globalCoords );
IntVec2 GetChunkCenter( IntVec2 const& chunkCoords );
IntVec3 GlobalCoordsToLocalCoords( IntVec3 const& globalCoords );
IntVec3 GetGlobalCoords( IntVec2 const& chunkCoords, int blockIndex );
IntVec3 GetGlobalCoords( IntVec2 const& chunkCoords, const IntVec3& localCoords );
IntVec3 GetGlobalCoords( Vec3 const& position );
IntVec2 GetGlobalCoords( IntVec2 const& chunkCoords, const IntVec2& localCoords );
IntVec3 ChunkCoordsToGlobalCoords( IntVec2 const& chunkCoord );


// Old generation

//	/*
	//	// Derive deterministic seeds for each noise channel
	//	unsigned int terrainSeed = GAME_SEED;
	//	unsigned int humiditySeed = GAME_SEED + 1;
	//	unsigned int temperatureSeed = GAME_SEED + 2;
	//	unsigned int hillSeed = GAME_SEED + 3;
	//	unsigned int oceanSeed = GAME_SEED + 4;
	//	unsigned int dirtSeed = GAME_SEED + 5;

	//	// Allocate per-(x,y) maps
	//	int heightMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	//	int dirtDepthMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	//	float humidityMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	//	float temperatureMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];

	//	// Pass 1: compute surface & biome fields per (x,y) pillar
	//	for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	//	{
	//		for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
	//		{
	//			int globalX = ( m_coords.x * CHUNK_SIZE_X ) + indexX;
	//			int globalY = ( m_coords.y * CHUNK_SIZE_Y ) + indexY;

	//			float humidity = 0.5f + 0.5f * Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, humiditySeed );

	//			float temperature = Get2dNoiseNegOneToOne( globalX, globalY, temperatureSeed ) * TEMPERATURE_RAW_NOISE_SCALE;
	//			temperature += 0.5f + 0.5f * Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, temperatureSeed );

	//			float rawHill = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				HILLINESS_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, hillSeed );
	//			float hill = SmoothStep3( RangeMap( rawHill, -1.f, 1.f, 0.f, 1.f ) );

	//			float ocean = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				OCEANESS_NOISE_SCALE, OCEANESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, oceanSeed );

	//			float rawTerrain = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				TERRAIN_NOISE_SCALE, TERRAIN_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, terrainSeed );

	//			// Base terrain height with river/hill shaping
	//			float terrainHeightF = DEFAULT_TERRAIN_HEIGHT + ( hill *
	//				RangeMap( fabsf( rawTerrain ), 0.f, 1.f, -RIVER_DEPTH, DEFAULT_TERRAIN_HEIGHT ) );

	//			// Ocean depressions
	//			if( ocean > OCEAN_START_THRESHOLD )
	//			{
	//				float oceanBlend = RangeMapClamped( ocean, OCEAN_START_THRESHOLD, OCEAN_END_THRESHOLD, 0.f, 1.f );
	//				terrainHeightF -= Interpolate( 0.f, OCEAN_DEPTH, oceanBlend );
	//			}

	//			// Dirt layer thickness driven by noise
	//			float dirtDepthPct = Get2dNoiseZeroToOne( globalX, globalY, dirtSeed );
	//			float dirtDepth = MIN_DIRT_OFFSET_Z + std::round( dirtDepthPct * ( MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z ) );

	//			int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
	//			humidityMapXY[ indexXY ] = humidity;
	//			temperatureMap[ indexXY ] = temperature;
	//			heightMapXY[ indexXY ] = static_cast<int>( floorf( terrainHeightF ) );
	//			dirtDepthMapXY[ indexXY ] = static_cast<int>( dirtDepth );
	//		}
	//	}

	//	// Pass 2: assign block types for every (x,y,z)
	//	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	//	{
	//		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	//		{
	//			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
	//			{
	//				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
	//				IntVec3 globalCoords = GetGlobalCoords( m_coords, localCoords );
	//				int index = LocalCoordsToIndex( localCoords );
	//				int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
	//				BlockType type = BlockType::AIR;
	//				Block& currentBlock = m_blocks[ index ];

	//				float humidity = humidityMapXY[ indexXY ];
	//				float temperature = temperatureMap[ indexXY ];
	//				int terrainHeight = heightMapXY[ indexXY ];
	//				int dirtDepth = dirtDepthMapXY[ indexXY ];

	//				// Temperature-driven ice ceiling depth
	//				int iceDepth = static_cast<int>( DEFAULT_TERRAIN_HEIGHT - floorf( RangeMapClamped(
	//					temperature, ICE_TEMPERATURE_MAX, ICE_TEMPERATURE_MIN, ICE_DEPTH_MIN, ICE_DEPTH_MAX ) ) );

	//				// Water and ice between surface and sea level
	//				if( globalCoords.z > terrainHeight && globalCoords.z < SEA_LEVEL_Z )
	//				{
	//					type = BlockType::WATER;
	//					if( temperature < 0.38f && globalCoords.z > iceDepth )
	//					{
	//						type = BlockType::ICE;
	//					}

	//					currentBlock.m_type = type;
	//				}

	//				// Surface block (grass vs sand by humidity and elevation)
	//				if( globalCoords.z == terrainHeight )
	//				{
	//					type = BlockType::GRASS;
	//					if( humidity < MIN_SAND_HUMIDITY )
	//					{
	//						type = BlockType::SAND;
	//					}
	//					if( humidity < MAX_SAND_HUMIDITY && terrainHeight <= DEFAULT_TERRAIN_HEIGHT )
	//					{
	//						type = BlockType::SAND;
	//					}

	//					currentBlock.m_type = type;
	//				}

	//				// Subsurface: dirt or sand cap above stone/ores
	//				int dirtTopZ = terrainHeight - dirtDepth;
	//				int sandTopZ = terrainHeight - static_cast<int>( floorf( RangeMapClamped(
	//					humidity, MIN_SAND_DEPTH_HUMIDITY, MAX_SAND_HUMIDITY, SAND_DEPTH_MIN, SAND_DEPTH_MAX ) ) );

	//				if( globalCoords.z < terrainHeight && globalCoords.z >= dirtTopZ )
	//				{
	//					type = BlockType::DIRT;
	//					if( globalCoords.z > sandTopZ )
	//					{
	//						type = BlockType::SAND;
	//					}

	//					currentBlock.m_type = type;
	//				}

	//				// Deep underground: special layers, lava/obsidian, ores, stone
	//				if( globalCoords.z < dirtTopZ )
	//				{
	//					if( globalCoords.z == OBSIDIAN_Z )
	//					{
	//						type = BlockType::OBSIDIAN;
	//					}
	//					else if( globalCoords.z == LAVA_Z )
	//					{
	//						type = BlockType::LAVA;
	//					}
	//					else
	//					{
	//						float oreNoise = Get3dNoiseZeroToOne( globalCoords.x, globalCoords.y, globalCoords.z );
	//						if( oreNoise < DIAMOND_CHANCE )
	//						{
	//							type = BlockType::DIAMOND;
	//						}
	//						else if( oreNoise < GOLD_CHANCE )
	//						{
	//							type = BlockType::GOLD;
	//						}
	//						else if( oreNoise < IRON_CHANCE )
	//						{
	//							type = BlockType::IRON;
	//						}
	//						else if( oreNoise < COAL_CHANCE )
	//						{
	//							type = BlockType::COAL;
	//						}
	//						else
	//						{
	//							type = BlockType::STONE;
	//						}
	//					}

	//					currentBlock.m_type = type;
	//				}
	//			}
	//		}
	//	}
	// */
