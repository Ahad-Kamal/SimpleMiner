#pragma once


//-----------------------------------------------------------------------------------------------
class Chunk;
struct Block;

//-----------------------------------------------------------------------------------------------
class BlockIterator
{
public:
	BlockIterator() = default;
	BlockIterator( Chunk* chunk, int blockIndex );

	Block* GetBlock();
	BlockIterator GetNorthNeighbor();
	BlockIterator GetSouthNeighbor();
	BlockIterator GetEastNeighbor();
	BlockIterator GetWestNeighbor();
	BlockIterator GetAboveNeighbor();
	BlockIterator GetBelowNeighbor();
	bool IsValid();

public:
	Chunk* m_chunk = nullptr;
	int m_blockIndex = -1;
};