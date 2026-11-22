#pragma once
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Game/Framework/GameCommon.hpp"


//-----------------------------------------------------------------------------------------------
class Game;

//-----------------------------------------------------------------------------------------------
enum class PhysicsMode
{
	WALKING,
	FLYING,
	NO_CLIP
};

//-----------------------------------------------------------------------------------------------
class Entity
{
public:
	Entity( Game* game, Vec3 const& startPos );
	virtual ~Entity();

	virtual void Update( float deltaSeconds ) = 0;
	virtual void Render() const = 0;

	void UpdatePhysics( float deltaSeconds );
	void AddForce( Vec3 const& force );
	void AddImpulse( Vec3 const& impulse );
	void AddDirection( float yawDegrees );
	void MoveInDirection( Vec3 const& direction, float speed );
	void TurnInDirection( Vec3 const& direction, float maxAmt );

	virtual Mat44 GetModelToWorldTransform() const;

	GameRaycasts MakeGroundRaycasts( float deltaSeconds );
	bool UpdateIsGrounded( float deltaSeconds );
	GameRaycasts MakeCollisionRaycasts( float deltaSeconds );
	void UpdateCollision( float deltaSeconds );

public:
	Game*	m_game = nullptr;

	Vec3	m_position;
	Vec3	m_velocity;
	Vec3	m_acceleration;

	EulerAngles m_orientation;
	float	m_angualrVelocity = 0.f; // spin rate, in degrees per second

	Rgba8	m_color = Rgba8::WHITE;
	AABB3	m_physicsBody;
	PhysicsMode m_physicsMode = PhysicsMode::WALKING;
	bool	m_isGrounded;
};