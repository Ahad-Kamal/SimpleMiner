#include "Game/Gameplay/Block.hpp"


//-----------------------------------------------------------------------------------------------
Block::Block( BlockType type )
	: m_type( type )
{
}

//-----------------------------------------------------------------------------------------------
unsigned int Block::GetIndoorLighting()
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
unsigned int Block::GetOutdoorLighting()
{
	return ( m_lightInfluence & LIGHT_MASK_OUTDOOR ) >> 4; 
}

//-----------------------------------------------------------------------------------------------
void Block::SetOutdoorLighting( unsigned int outdoorLightValue )
{
	outdoorLightValue = outdoorLightValue << 4;
	unsigned int indoorOnlyLight = m_lightInfluence & LIGHT_MASK_INDOOR;
	m_lightInfluence = static_cast<uint8_t>( indoorOnlyLight | outdoorLightValue );
}