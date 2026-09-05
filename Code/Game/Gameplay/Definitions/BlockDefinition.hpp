#pragma once
#include "Game/Gameplay/Block.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/AABB2.hpp"
#include <vector>
#include <string>


//-----------------------------------------------------------------------------------------------
class BlockDefinition
{
public: 
	static void InitializeBlockDefs();

	std::string GetName() const;
	bool IsVisible() const;
	bool IsSolid() const;
	bool IsOpaque() const;
	float GetIndoorLighting() const;
	AABB2 GetTopUVs() const;
	AABB2 GetBottomUVs() const;
	AABB2 GetSideUVs() const;

	static int GetSpriteIndexFromSpriteCoords( IntVec2 coords );
	static BlockDefinition GetBlockDefFromType( BlockType type );

public:
	static std::vector<BlockDefinition> s_blockDefs;

private:
	static IntVec2 s_spriteSheetDimensions;

	std::string m_name;
	bool m_isVisible = false;
	bool m_isSolid = false;
	bool m_isOpaque = false;
	float m_indoorLighting = 0;

	IntVec2 m_topSpriteCoords;
	IntVec2 m_bottomSpriteCoords;
	IntVec2 m_sideSpriteCoords;

	AABB2 m_topUVs;
	AABB2 m_bottomUVs;
	AABB2 m_sideUVs;
};