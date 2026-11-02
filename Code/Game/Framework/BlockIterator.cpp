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
	if( m_blockIndex < 0 || m_blockIndex >= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z )
	{
		return BlockIterator();
	}

	int yCoord = IndexToLocalY( m_blockIndex );
	if( yCoord != CHUNK_MAX_Y )
	{
		int newIndex = m_blockIndex + ( 1 << CHUNK_BITS_X );
		BlockIterator newBlockIter = BlockIterator( m_chunk, newIndex );
		return newBlockIter;
	}
	else
	{
		int newIndex = m_blockIndex & ~CHUNK_MASK_Y;
		BlockIterator newBlockIter = BlockIterator( m_chunk->m_northNeighbor, newIndex );
		return newBlockIter;
	}
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetSouthNeighbor()
{
	if( m_blockIndex < 0 || m_blockIndex >= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z )
	{
		return BlockIterator();
	}

	int yCoord = IndexToLocalY( m_blockIndex );
	if( yCoord != 0 )
	{
		int newIndex = m_blockIndex - ( 1 << CHUNK_BITS_X );
		BlockIterator newBlockIter = BlockIterator( m_chunk, newIndex );
		return newBlockIter;
	}
	else
	{
		int newIndex = m_blockIndex | CHUNK_MASK_Y;
		BlockIterator newBlockIter = BlockIterator( m_chunk->m_southNeighbor, newIndex );
		return newBlockIter;
	}
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetEastNeighbor()
{
	if( m_blockIndex < 0 || m_blockIndex >= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z )
	{
		return BlockIterator();
	}

	int xCoord = IndexToLocalX( m_blockIndex );
	if( xCoord != CHUNK_MAX_X )
	{
		BlockIterator newBlockIter = BlockIterator( m_chunk, m_blockIndex + 1 );
		return newBlockIter;
	}
	else
	{
		int newIndex = m_blockIndex & ~CHUNK_MASK_X;
		BlockIterator newBlockIter = BlockIterator( m_chunk->m_eastNeighbor, newIndex );
		return newBlockIter;
	}
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetWestNeighbor()
{
	if( m_blockIndex < 0 || m_blockIndex >= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z )
	{
		return BlockIterator();
	}

	int xCoord = IndexToLocalX( m_blockIndex );
	if( xCoord != 0 )
	{
		BlockIterator newBlockIter = BlockIterator( m_chunk, m_blockIndex - 1 );
		return newBlockIter;
	}
	else
	{
		int newIndex = m_blockIndex | CHUNK_MASK_X;
		BlockIterator newBlockIter = BlockIterator( m_chunk->m_westNeighbor, newIndex );
		return newBlockIter;
	}
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetAboveNeighbor()
{
	if( m_blockIndex < 0 || m_blockIndex >= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z )
	{
		return BlockIterator();
	}

	int zCoord = IndexToLocalZ( m_blockIndex );
	if( zCoord < CHUNK_MAX_Z )
	{
		int newIndex = m_blockIndex + ( 1 << ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
		BlockIterator newBlockIter = BlockIterator( m_chunk, newIndex );
		return newBlockIter;
	}

	return BlockIterator();
}

//-----------------------------------------------------------------------------------------------
BlockIterator BlockIterator::GetBelowNeighbor()
{
	if( m_blockIndex < 0 || m_blockIndex >= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z )
	{
		return BlockIterator();
	}

	int zCoord = IndexToLocalZ( m_blockIndex );
	if( zCoord > 0 )
	{
		int newIndex = m_blockIndex - ( 1 << ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
		BlockIterator newBlockIter = BlockIterator( m_chunk, newIndex );
		return newBlockIter;
	}

	return BlockIterator();
}

//-----------------------------------------------------------------------------------------------
bool BlockIterator::IsValid()
{
	return ( m_chunk && m_blockIndex != -1 && m_chunk->m_blocks.size() == BLOCKS_PER_CHUNK );
}