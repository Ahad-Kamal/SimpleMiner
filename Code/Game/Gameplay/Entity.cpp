#include "Game/Gameplay/Entity.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/World.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"


//-----------------------------------------------------------------------------------------------
Entity::Entity( Game* game, Vec3 const& startPos )
	: m_game( game )
	, m_position( startPos )
{
}

//-----------------------------------------------------------------------------------------------
Entity::~Entity()
{

}

//-----------------------------------------------------------------------------------------------
void Entity::UpdatePhysics( float deltaSeconds )
{
	if( !m_isGrounded )
	{
		AddForce( Vec3( 0.f, 0.f, -GRAVITY ) * deltaSeconds );
	}
	else
	{
		m_velocity.z = 0.f;
	}

	if( m_velocity.z < 0.f )
	{
		Vec3 dragForce = Vec3( -m_velocity.x * ENTITY_DRAG, -m_velocity.y * ENTITY_DRAG, -m_velocity.z * ENTITY_DRAG * 0.1f );
		AddForce( dragForce );
	}
	else
	{
		Vec3 dragForce = Vec3( -m_velocity.x * ENTITY_DRAG, -m_velocity.y * ENTITY_DRAG, -m_velocity.z * ENTITY_DRAG );
		AddForce( dragForce );
	}
	

	m_position += m_velocity * deltaSeconds;
	m_velocity += m_acceleration * deltaSeconds;
	m_acceleration = Vec3();
}

//-----------------------------------------------------------------------------------------------
void Entity::AddForce( Vec3 const& force )
{
	m_acceleration += force;
}

//-----------------------------------------------------------------------------------------------
void Entity::AddImpulse( Vec3 const& impulse )
{
	m_velocity += impulse;
}

//-----------------------------------------------------------------------------------------------
void Entity::AddDirection( float yawDegrees )
{
	m_orientation.m_yawDegrees += yawDegrees;
}

//-----------------------------------------------------------------------------------------------
void Entity::MoveInDirection( Vec3 const& direction, float speed )
{
	float forceMagnitude = speed * ENTITY_DRAG;
	Vec3 force = Vec3( direction.x * forceMagnitude, direction.y * forceMagnitude, direction.z * forceMagnitude );
	AddForce( force );
}

//-----------------------------------------------------------------------------------------------
void Entity::TurnInDirection( Vec3 const& direction, float maxAmt )
{
	float currentYaw = m_orientation.m_yawDegrees;
	Vec3 directionNormalized = direction.GetNormalized();
	float targetYawRadians = atan2f( directionNormalized.y, directionNormalized.x );
	float targetYaw = ConvertRadiansToDegrees( targetYawRadians );

	float turnAmt = GetShortestAngularDispDegrees( currentYaw, targetYaw );
	m_orientation.m_yawDegrees += GetClamped( turnAmt, -maxAmt, maxAmt );
}

//-----------------------------------------------------------------------------------------------
Mat44 Entity::GetModelToWorldTransform() const
{
	Mat44 modelMatrix;
	modelMatrix.AppendTranslation3D( m_position );
	modelMatrix.Append( m_orientation.GetAsMatrix_IFwd_JLeft_KUp() );
	return modelMatrix;
}

//-----------------------------------------------------------------------------------------------
GameRaycasts Entity::MakeGroundRaycasts( float deltaSeconds )
{
	Vec3 frRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z - PLAYER_EYE_HEIGHT );
	Vec3 flRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z - PLAYER_EYE_HEIGHT );
	Vec3 brRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z - PLAYER_EYE_HEIGHT );
	Vec3 blRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z - PLAYER_EYE_HEIGHT );

	GameRaycasts raycasts;

	GameRaycastResult frRaycast;
	frRaycast.m_rayStartPos = frRayStart;
	frRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	float distance = m_velocity.z * deltaSeconds;
	frRaycast.m_rayMaxLength = GetClampedMax( distance, 0.f );
	raycasts.push_back( frRaycast );

	GameRaycastResult flRaycast;
	flRaycast.m_rayStartPos = flRayStart;
	flRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	distance = m_velocity.z * deltaSeconds;
	flRaycast.m_rayMaxLength = GetClampedMax( distance, 0.f );
	raycasts.push_back( flRaycast );

	GameRaycastResult brRaycast;
	brRaycast.m_rayStartPos = brRayStart;
	brRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	distance = m_velocity.z * deltaSeconds;
	brRaycast.m_rayMaxLength = GetClampedMax( distance, 0.f );
	raycasts.push_back( brRaycast );

	GameRaycastResult blRaycast;
	blRaycast.m_rayStartPos = blRayStart;
	blRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	distance = m_velocity.z * deltaSeconds;
	blRaycast.m_rayMaxLength = GetClampedMax( distance, 0.f );
	raycasts.push_back( blRaycast );

	return raycasts;
}

//-----------------------------------------------------------------------------------------------
bool Entity::UpdateIsGrounded( float deltaSeconds )
{
	GameRaycasts raycasts = MakeGroundRaycasts( deltaSeconds );
	bool didHit = false;

	for( unsigned int rayIndex = 0; rayIndex < raycasts.size(); rayIndex++ )
	{
		GameRaycastResult& raycast = raycasts[ rayIndex ];
		g_game->m_world->RaycastVsWorld( raycast );

		if( raycast.m_didImpact )
		{
			didHit = true;
		}
	}

	return didHit;
}