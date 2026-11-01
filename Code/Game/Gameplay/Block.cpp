#include "Game/Gameplay/Block.hpp"
#include "Definitions/BlockDefinition.hpp"


//-----------------------------------------------------------------------------------------------
Block::Block( BlockType type )
	: m_type( type )
{
}

//-----------------------------------------------------------------------------------------------
unsigned int Block::GetIndoorLighting() const
{
	return m_lightInfluence & LIGHT_MASK_INDOOR; 
}

//-----------------------------------------------------------------------------------------------
void Block::SetIndoorLighting( unsigned int indoorLightValue )
{
	unsigned int indoorOnlyLight = indoorLightValue & LIGHT_MASK_INDOOR;
	unsigned int outdoorOnlyLight = m_lightInfluence & LIGHT_MASK_OUTDOOR;
	m_lightInfluence = static_cast<uint8_t>( indoorOnlyLight | outdoorOnlyLight );
}

//-----------------------------------------------------------------------------------------------
unsigned int Block::GetOutdoorLighting() const
{
	return ( m_lightInfluence & LIGHT_MASK_OUTDOOR ) >> 4; 
}

//-----------------------------------------------------------------------------------------------
void Block::SetOutdoorLighting( unsigned int outdoorLightValue )
{
	unsigned int outdoorOnlyLight = ( outdoorLightValue & LIGHT_MASK_INDOOR ) << 4;
	unsigned int indoorOnlyLight = m_lightInfluence & LIGHT_MASK_INDOOR;
	m_lightInfluence = static_cast<uint8_t>( indoorOnlyLight | outdoorOnlyLight );
}

//-----------------------------------------------------------------------------------------------
void Block::SetFlagsBasedOnType()
{
	BlockDefinition blockDef = BlockDefinition::GetBlockDefFromType( m_type );

	if( blockDef.IsOpaque() )
	{
		SetIsFullOpaque( true );
	}
	else
	{
		SetIsFullOpaque( false );
	}

	if( blockDef.IsSolid() )
	{
		SetIsSolid( true );
	}
	else
	{
		SetIsSolid( false );
	}

	if( blockDef.IsVisible() )
	{
		SetIsVisible( true );
	}
	else
	{
		SetIsVisible( false );
	}
}

//-----------------------------------------------------------------------------------------------
bool Block::GetIsSky()
{
	return ( m_bitFlag & BLOCK_BIT_MASK_IS_SKY ) != 0;
}

//-----------------------------------------------------------------------------------------------
void Block::SetIsSky( bool isSky )
{
	if( isSky )
	{
		m_bitFlag |= BLOCK_BIT_MASK_IS_SKY;
	}
	else
	{
		m_bitFlag &= ~BLOCK_BIT_MASK_IS_SKY;
	}
}

//-----------------------------------------------------------------------------------------------
bool Block::GetIsLightDirty()
{
	return ( m_bitFlag & BLOCK_BIT_MASK_IS_LIGHT_DIRTY ) != 0;
}

//-----------------------------------------------------------------------------------------------
void Block::SetIsLightDirty( bool isDirty )
{
	if( isDirty )
	{
		m_bitFlag |= BLOCK_BIT_MASK_IS_LIGHT_DIRTY;
	}
	else
	{
		m_bitFlag &= ~BLOCK_BIT_MASK_IS_LIGHT_DIRTY;
	}
}

//-----------------------------------------------------------------------------------------------
bool Block::GetIsFullOpaque()
{
	return ( m_bitFlag & BLOCK_BIT_MASK_IS_FULL_OPAQUE ) != 0;
}

//-----------------------------------------------------------------------------------------------
void Block::SetIsFullOpaque( bool isOpaque )
{
	if( isOpaque )
	{
		m_bitFlag |= BLOCK_BIT_MASK_IS_FULL_OPAQUE;
	}
	else
	{
		m_bitFlag &= ~BLOCK_BIT_MASK_IS_FULL_OPAQUE;
	}
}

//-----------------------------------------------------------------------------------------------
bool Block::GetIsSolid()
{
	return ( m_bitFlag & BLOCK_BIT_MASK_IS_SOLID ) != 0;
}

//-----------------------------------------------------------------------------------------------
void Block::SetIsSolid( bool isSolid )
{
	if( isSolid )
	{
		m_bitFlag |= BLOCK_BIT_MASK_IS_SOLID;
	}
	else
	{
		m_bitFlag &= ~BLOCK_BIT_MASK_IS_SOLID;
	}
}

//-----------------------------------------------------------------------------------------------
bool Block::GetIsVisible()
{
	return ( m_bitFlag & BLOCK_BIT_MASK_IS_VISIBLE ) != 0;
}

//-----------------------------------------------------------------------------------------------
void Block::SetIsVisible( bool isVisible )
{
	if( isVisible )
	{
		m_bitFlag |= BLOCK_BIT_MASK_IS_VISIBLE;
	}
	else
	{
		m_bitFlag &= ~BLOCK_BIT_MASK_IS_VISIBLE;
	}
}