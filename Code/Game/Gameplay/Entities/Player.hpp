#pragma once
#include "Game/Gameplay/Entity.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
struct EulerAngles;
class World;

//-----------------------------------------------------------------------------------------------
class Player : public Entity
{
public:
	Player( Vec3 const& startingPosition, EulerAngles orientation );
	~Player();

	void Update( float deltaSeconds ) override;
	void Render() const override;

	void MineClosestBlock();

	void KeyboardControls( float deltaSeconds );
	void ControllerControls( float deltaSeconds );

private:
	VertexList m_debugVertices;
	World* m_owner;
};