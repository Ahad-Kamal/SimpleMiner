#pragma once
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/FloatRange.hpp"


//-----------------------------------------------------------------------------------------------
struct Vec2;
struct Rgba8;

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
