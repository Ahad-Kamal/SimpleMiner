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
struct Block
{
public:
	Block() = delete;
	Block( BlockType type );


public:
	BlockType m_type = BlockType::AIR;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Block> Blocks;