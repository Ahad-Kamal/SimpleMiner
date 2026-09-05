#include "Game/Framework/BlockIterator.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Game/Gameplay/Chunk.hpp"


//-----------------------------------------------------------------------------------------------
BlockIterator::BlockIterator( Chunk* chunk, int blockIndex )
	: m_chunk( chunk )
	, m_blockIndex( blockIndex )
{
}

//-----------------------------------------------------------------------------------------------
Block* BlockIterator::GetBlock()
{
	return &m_chunk->m_blocks[ m_blockIndex ];
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetNorthNeighbor()
{
	return BlockIterator();
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetSouthNeighbor()
{
	return BlockIterator();
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetEastNeighbor()
{
	int xCoord = IndexToLocalX( m_blockIndex );
	if( xCoord != CHUNK_MAX_X )
	{
		BlockIterator newBlockIter = BlockIterator( m_chunk, m_blockIndex + 1 );
		return newBlockIter;
	}
	else
	{
		return BlockIterator();
	}
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetWestNeighbor()
{
	int xCoord = IndexToLocalX( m_blockIndex );
	if( xCoord != 0 )
	{
		BlockIterator newBlockIter = BlockIterator( m_chunk, m_blockIndex - 1 );
		return newBlockIter;
	}
	else
	{
		return BlockIterator();
	}
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetAboveNeighbor()
{

}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetBelowNeighbor()
{

}
