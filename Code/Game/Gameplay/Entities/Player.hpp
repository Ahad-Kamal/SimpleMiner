#pragma once
#include "Game/Gameplay/Entity.hpp"
#include "Game/Gameplay/Block.hpp"
#include "Game/Gameplay/GameCamera.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include <string>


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

	void MineBlock();
	void AddBlock();
	BlockType GetBlockType() const;

	void KeyboardControls( float deltaSeconds );
	void ControllerControls( float deltaSeconds );

	void CycleMovementModes();
	void FreeFlyMovement( float deltaSeconds, Vec3 const& forwardVector, float speedFactor );
	void RegularMovement( float deltaSeconds, Vec3 const& forwardVector, float speedFactor );
	void CameraMovement( float deltaSeconds, Vec3 const& forwardVector, float speedFactor );

	void AddVertsForPlayer();
	void UpdateDebug();

	std::string GetPhysicsModeAsString();

private:
	World* m_owner;

	VertexList m_vertices;
	VertexList m_debugVertices;
	VertexList m_debugBasisVerts;

	BlockType m_blockToAdd = BlockType::GLOWSTONE;
	BlockIterator m_hoveredBlock;

	Vec3 m_rayPosition;
	EulerAngles m_rayOrientation;

public:
	GameCamera m_gameCamera;
	bool m_lockRaycast = false;
	bool m_drawRaycast = false;
};