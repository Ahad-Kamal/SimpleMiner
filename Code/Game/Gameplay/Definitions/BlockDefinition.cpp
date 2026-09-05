#include "Game/Gameplay/Definitions/BlockDefinition.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Renderer/SpriteDefinition.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"


//-----------------------------------------------------------------------------------------------
std::vector<BlockDefinition> BlockDefinition::s_blockDefs;
IntVec2 BlockDefinition::s_spriteSheetDimensions = IntVec2( 8, 8 );

//-----------------------------------------------------------------------------------------------
void BlockDefinition::InitializeBlockDefs()
{
	// Read in BlockSpriteSheet_BlockDefinitions.xml
	XmlDocument blockDefs;
	blockDefs.LoadFile( "Data/Definitions/BlockSpriteSheet_BlockDefinitions.xml" );
	int numBlockDefs = blockDefs.FirstChildElement()->ChildElementCount();
	s_blockDefs.resize( numBlockDefs );

	XmlElement* currentElement = blockDefs.FirstChildElement()->FirstChildElement();
	for( int elementIndex = 0; elementIndex < numBlockDefs; elementIndex++ )
	{
		NamedStrings blockDefBlackboard;
		blockDefBlackboard.PopulateFromXmlElementAttributes( *currentElement );

		s_blockDefs[ elementIndex ].m_name = blockDefBlackboard.GetValue( "name", "" );
		s_blockDefs[ elementIndex ].m_isVisible = blockDefBlackboard.GetValue( "isVisible", false );
		s_blockDefs[ elementIndex ].m_isSolid = blockDefBlackboard.GetValue( "isSolid", false );
		s_blockDefs[ elementIndex ].m_isOpaque = blockDefBlackboard.GetValue( "isOpaque", false );
		s_blockDefs[ elementIndex ].m_indoorLighting = blockDefBlackboard.GetValue( "indoorLighting", 0.f );
		s_blockDefs[ elementIndex ].m_topSpriteCoords = blockDefBlackboard.GetValue( "topSpriteCoords", IntVec2( -1, -1 ) );
		s_blockDefs[ elementIndex ].m_bottomSpriteCoords = blockDefBlackboard.GetValue( "bottomSpriteCoords", IntVec2( -1, -1 ) );
		s_blockDefs[ elementIndex ].m_sideSpriteCoords = blockDefBlackboard.GetValue( "sideSpriteCoords", IntVec2( -1, -1 ) );

		if( s_blockDefs[ elementIndex ].m_topSpriteCoords != IntVec2( -1, -1 ) )
		{
			int floorSpriteIndex = GetSpriteIndexFromSpriteCoords( s_blockDefs[ elementIndex ].m_topSpriteCoords );
			const SpriteDefinition& floorSpriteDef = g_terrainSpriteSheet->GetSpriteDef( floorSpriteIndex );
			s_blockDefs[ elementIndex ].m_topUVs = floorSpriteDef.GetUVs();
		}

		if( s_blockDefs[ elementIndex ].m_bottomSpriteCoords != IntVec2( -1, -1 ) )
		{
			int ceilingSpriteIndex = GetSpriteIndexFromSpriteCoords( s_blockDefs[ elementIndex ].m_bottomSpriteCoords );
			const SpriteDefinition& ceilingSpriteDef = g_terrainSpriteSheet->GetSpriteDef( ceilingSpriteIndex );
			s_blockDefs[ elementIndex ].m_bottomUVs = ceilingSpriteDef.GetUVs();
		}

		if( s_blockDefs[ elementIndex ].m_sideSpriteCoords != IntVec2( -1, -1 ) )
		{
			int wallSpriteIndex = GetSpriteIndexFromSpriteCoords( s_blockDefs[ elementIndex ].m_sideSpriteCoords );
			const SpriteDefinition& wallSpriteDef = g_terrainSpriteSheet->GetSpriteDef( wallSpriteIndex );
			s_blockDefs[ elementIndex ].m_sideUVs = wallSpriteDef.GetUVs();
		}

		currentElement = currentElement->NextSiblingElement();
	}
}

//-----------------------------------------------------------------------------------------------
std::string BlockDefinition::GetName() const
{
	return m_name;
}

//-----------------------------------------------------------------------------------------------
bool BlockDefinition::IsVisible() const
{
	return m_isVisible;
}

//-----------------------------------------------------------------------------------------------
bool BlockDefinition::IsSolid() const
{
	return m_isSolid;
}

//-----------------------------------------------------------------------------------------------
bool BlockDefinition::IsOpaque() const
{
	return m_isOpaque;
}

//-----------------------------------------------------------------------------------------------
float BlockDefinition::GetIndoorLighting() const
{
	return m_indoorLighting;
}

//-----------------------------------------------------------------------------------------------
AABB2 BlockDefinition::GetTopUVs() const
{
	return m_topUVs;
}

//-----------------------------------------------------------------------------------------------
AABB2 BlockDefinition::GetBottomUVs() const
{
	return m_bottomUVs;
}

//-----------------------------------------------------------------------------------------------
AABB2 BlockDefinition::GetSideUVs() const
{
	return m_sideUVs;
}

//-----------------------------------------------------------------------------------------------
int BlockDefinition::GetSpriteIndexFromSpriteCoords( IntVec2 coords )
{
	return ( coords.y * s_spriteSheetDimensions.x ) + coords.x;
}

//-----------------------------------------------------------------------------------------------
BlockDefinition BlockDefinition::GetBlockDefFromType( BlockType type )
{
	return s_blockDefs[ static_cast<int>( type ) ];
}
