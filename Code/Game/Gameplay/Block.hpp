#pragma once
#include <vector>


//-----------------------------------------------------------------------------------------------
enum class BlockType
{
	INVALID = -1,
	AIR,
	GRASS,
	GRASS_LIGHT,
	GRASS_DARK,
	GRASS_YELLOW,
	DIRT,
	STONE,
	COAL,
	IRON,
	GOLD,
	DIAMOND,
	WATER,
	GLOWSTONE,
	COBBLESTONE,
	CHISELED_BRICK,
	SAND,
	SNOW,
	ICE,
	OBSIDIAN,
	ACACIA_LOG,
	ACACIA_PLANKS,
	ACACIA_LEAVES,
	BIRCH_LOG,
	BIRCH_PLANKS,
	BIRCH_LEAVES,
	JUNGLE_LOG,
	JUNGLE_PLANKS,
	JUNGLE_LEAVES,
	OAK_LOG,
	OAK_PLANKS,
	OAK_LEAVES,
	SPRUCE_LOG,
	SPRUCE_PLANKS,
	SPRUCE_LEAVES,
	SPRUCE_LEAVES_SNOW,
	CACTUS_LOG,
	LAVA,
	NUM_BLOCK_TYPES
};

//-----------------------------------------------------------------------------------------------
enum class BiomeType
{
	INVALID = -1,
	OCEAN,
	DEEP_OCEAN,
	FROZEN_OCEAN,
	BEACH,
	SNOWY_BEACH,
	DESERT,
	SAVANNA,
	PLAINS,
	SNOWY_PLAINS,
	FOREST,
	JUNGLE,
	TAIGA,
	SNOWY_TAIGA,
	STONY_PEAKS,
	SNOWY_PEAKS,
	NUM_BIOMES
};

//-----------------------------------------------------------------------------------------------
enum class InlandType
{
	DEEP_OCEAN,
	OCEAN,
	COAST,
	NEAR_INLAND,
	MID_INLAND,
	FAR_INLAND,
	NUM_INLAND_TYPES
};

//-----------------------------------------------------------------------------------------------
constexpr uint8_t LIGHT_MASK_INDOOR = 15;
constexpr uint8_t LIGHT_MASK_OUTDOOR = 240;

constexpr uint8_t BLOCK_BIT_MASK_IS_SKY = 1;
constexpr uint8_t BLOCK_BIT_MASK_IS_LIGHT_DIRTY = 2;
constexpr uint8_t BLOCK_BIT_MASK_IS_FULL_OPAQUE = 4;
constexpr uint8_t BLOCK_BIT_MASK_IS_SOLID = 8;
constexpr uint8_t BLOCK_BIT_MASK_IS_VISIBLE = 16;

//-----------------------------------------------------------------------------------------------
struct Block
{
public:
	Block() = delete;
	Block( BlockType type );

	unsigned int GetIndoorLighting();
	void SetIndoorLighting( unsigned int indoorLightValue );

	unsigned int GetOutdoorLighting();
	void SetOutdoorLighting( unsigned int outdoorLightValue );

public:
	BlockType m_type = BlockType::AIR;
	uint8_t m_lightInfluence = 0;
	uint8_t m_bitFlag = BLOCK_BIT_MASK_IS_SKY;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Block> Blocks;