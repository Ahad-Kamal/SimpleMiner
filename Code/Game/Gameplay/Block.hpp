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
constexpr uint8_t LIGHT_MASK_INDOOR = 0x0f;
constexpr uint8_t LIGHT_MASK_OUTDOOR = 0xf0;

constexpr uint8_t BLOCK_BIT_MASK_IS_SKY = 0x01;
constexpr uint8_t BLOCK_BIT_MASK_IS_LIGHT_DIRTY = 0x02;
constexpr uint8_t BLOCK_BIT_MASK_IS_FULL_OPAQUE = 0x04;
constexpr uint8_t BLOCK_BIT_MASK_IS_SOLID = 0x08;
constexpr uint8_t BLOCK_BIT_MASK_IS_VISIBLE = 0x10;

//-----------------------------------------------------------------------------------------------
struct Block
{
public:
	Block() = delete;
	Block( BlockType type );

	unsigned int GetIndoorLighting() const;
	void SetIndoorLighting( unsigned int indoorLightValue );
	unsigned int GetOutdoorLighting() const;
	void SetOutdoorLighting( unsigned int outdoorLightValue );

	void SetFlagsBasedOnType();

	bool GetIsSky();
	void SetIsSky( bool isSky );
	bool GetIsLightDirty();
	void SetIsLightDirty( bool isDirty );
	bool GetIsFullOpaque();
	void SetIsFullOpaque( bool isOpaque );
	bool GetIsSolid();
	void SetIsSolid( bool isSolid );
	bool GetIsVisible();
	void SetIsVisible( bool isVisible );

public:
	BlockType m_type = BlockType::AIR;
	uint8_t m_lightInfluence = 0;
	uint8_t m_bitFlag = 0;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Block> Blocks;