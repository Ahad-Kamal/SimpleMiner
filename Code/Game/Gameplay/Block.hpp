#pragma once
#include <vector>


//-----------------------------------------------------------------------------------------------
enum class BlockType
{
	INVALID = -1,
	AIR,
	GRASS,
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
	ACACIA_LEAVES,
	BIRCH_LOG,
	BIRCH_LEAVES,
	JUNGLE_LOG,
	JUNGLE_LEAVES,
	OAK_LOG,
	OAK_LEAVES,
	SPRUCE_LOG,
	SPRUCE_LEAVES,
	LAVA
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