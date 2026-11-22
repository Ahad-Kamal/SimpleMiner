#include "Game/Gameplay/Entity.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/World.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Core/DebugRender.hpp"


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
	if( m_physicsMode == PhysicsMode::WALKING )
	{
		if( !m_isGrounded )
		{
			AddForce( Vec3( 0.f, 0.f, -GRAVITY ) );
		}
		else
		{
			m_velocity.z = 0.f;
		}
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
	
	if( m_velocity.GetLengthSquared() > PLAYER_MAX_SPEED * PLAYER_MAX_SPEED )
	{
		m_velocity.GetClampledToMaxLength( PLAYER_MAX_SPEED );
	}

	m_velocity += m_acceleration * deltaSeconds;
	UpdateCollision( deltaSeconds );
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
	// f = forward, b = back, r = right, l = left

	Vec3 frRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z );
	Vec3 flRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z );
	Vec3 brRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z );
	Vec3 blRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z );

	GameRaycasts raycasts;
	float distance = -m_velocity.z * deltaSeconds;
	if( distance == 0.f )
	{
		distance = 0.05f;
	}

	GameRaycastResult frRaycast;
	frRaycast.m_rayStartPos = frRayStart;
	frRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	frRaycast.m_rayMaxLength = distance;
	raycasts.push_back( frRaycast );

	GameRaycastResult flRaycast;
	flRaycast.m_rayStartPos = flRayStart;
	flRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	flRaycast.m_rayMaxLength = distance;
	raycasts.push_back( flRaycast );

	GameRaycastResult brRaycast;
	brRaycast.m_rayStartPos = brRayStart;
	brRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	brRaycast.m_rayMaxLength = distance;
	raycasts.push_back( brRaycast );

	GameRaycastResult blRaycast;
	blRaycast.m_rayStartPos = blRayStart;
	blRaycast.m_rayFwdNormal = Vec3( 0.f, 0.f, -1.f );
	blRaycast.m_rayMaxLength = distance;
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

		if( g_game->m_entityDebug )
		{
			DebugAddWorldArrow( raycast.m_rayStartPos, raycast.m_impactPos, 0.02f, 0.f, Rgba8::YELLOW, Rgba8::YELLOW, DebugRenderMode::X_RAY );
		}
	}

	return didHit;
}

//-----------------------------------------------------------------------------------------------
GameRaycasts Entity::MakeCollisionRaycasts( float deltaSeconds )
{
	// f = forward, b = back, r = right, l = left, d = down, c = center, u = up

	Vec3 frdRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z );
	Vec3 fldRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z );
	Vec3 brdRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z );
	Vec3 bldRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z );

	Vec3 frcRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z + PLAYER_CENTER_HEIGHT );
	Vec3 flcRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z + PLAYER_CENTER_HEIGHT );
	Vec3 brcRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z + PLAYER_CENTER_HEIGHT );
	Vec3 blcRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z + PLAYER_CENTER_HEIGHT );

	Vec3 fruRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z + PLAYER_HEIGHT );
	Vec3 fluRayStart = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z + PLAYER_HEIGHT );
	Vec3 bruRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z + PLAYER_HEIGHT );
	Vec3 bluRayStart = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z + PLAYER_HEIGHT );

	GameRaycasts raycasts;
	Vec3 rayFwdNormal = m_velocity.GetNormalized();
	float distance = m_velocity.GetLength() * deltaSeconds;

	// Bottom Raycasts
	GameRaycastResult frdRaycast;
	frdRaycast.m_rayStartPos = frdRayStart;
	frdRaycast.m_rayFwdNormal = rayFwdNormal;
	frdRaycast.m_rayMaxLength = distance;
	raycasts.push_back( frdRaycast );

	GameRaycastResult fldRaycast;
	fldRaycast.m_rayStartPos = fldRayStart;
	fldRaycast.m_rayFwdNormal = rayFwdNormal;
	fldRaycast.m_rayMaxLength = distance;
	raycasts.push_back( fldRaycast );

	GameRaycastResult brdRaycast;
	brdRaycast.m_rayStartPos = brdRayStart;
	brdRaycast.m_rayFwdNormal = rayFwdNormal;
	brdRaycast.m_rayMaxLength = distance;
	raycasts.push_back( brdRaycast );

	GameRaycastResult bldRaycast;
	bldRaycast.m_rayStartPos = bldRayStart;
	bldRaycast.m_rayFwdNormal = rayFwdNormal;
	bldRaycast.m_rayMaxLength = distance;
	raycasts.push_back( bldRaycast );

	// Center Raycasts
	GameRaycastResult frcRaycast;
	frcRaycast.m_rayStartPos = frcRayStart;
	frcRaycast.m_rayFwdNormal = rayFwdNormal;
	frcRaycast.m_rayMaxLength = distance;
	raycasts.push_back( frcRaycast );

	GameRaycastResult flcRaycast;
	flcRaycast.m_rayStartPos = flcRayStart;
	flcRaycast.m_rayFwdNormal = rayFwdNormal;
	flcRaycast.m_rayMaxLength = distance;
	raycasts.push_back( flcRaycast );

	GameRaycastResult brcRaycast;
	brcRaycast.m_rayStartPos = brcRayStart;
	brcRaycast.m_rayFwdNormal = rayFwdNormal;
	brcRaycast.m_rayMaxLength = distance;
	raycasts.push_back( brcRaycast );

	GameRaycastResult blcRaycast;
	blcRaycast.m_rayStartPos = blcRayStart;
	blcRaycast.m_rayFwdNormal = rayFwdNormal;
	blcRaycast.m_rayMaxLength = distance;
	raycasts.push_back( blcRaycast );

	// Top Raycasts
	GameRaycastResult fruRaycast;
	fruRaycast.m_rayStartPos = fruRayStart;
	fruRaycast.m_rayFwdNormal = rayFwdNormal;
	fruRaycast.m_rayMaxLength = distance;
	raycasts.push_back( fruRaycast );

	GameRaycastResult fluRaycast;
	fluRaycast.m_rayStartPos = fluRayStart;
	fluRaycast.m_rayFwdNormal = rayFwdNormal;
	fluRaycast.m_rayMaxLength = distance;
	raycasts.push_back( fluRaycast );

	GameRaycastResult bruRaycast;
	bruRaycast.m_rayStartPos = bruRayStart;
	bruRaycast.m_rayFwdNormal = rayFwdNormal;
	bruRaycast.m_rayMaxLength = distance;
	raycasts.push_back( bruRaycast );

	GameRaycastResult bluRaycast;
	bluRaycast.m_rayStartPos = bluRayStart;
	bluRaycast.m_rayFwdNormal = rayFwdNormal;
	bluRaycast.m_rayMaxLength = distance;
	raycasts.push_back( bluRaycast );

	return raycasts;
}

//-----------------------------------------------------------------------------------------------
void Entity::UpdateCollision( float deltaSeconds )
{
	int hitCount = 0;
	Vec3 remainingDisplacement = m_velocity * deltaSeconds;
	float remainingDistance = remainingDisplacement.GetLength();

	while( remainingDistance > 0.f && hitCount < 3 )
	{
		GameRaycasts raycasts = MakeCollisionRaycasts( deltaSeconds );
		GameRaycastResult& closestImpactRay = raycasts[ 0 ];
		float closestImpactDist = FLT_MAX;
		
		for( unsigned int rayIndex = 0; rayIndex < raycasts.size(); rayIndex++ )
		{
			GameRaycastResult& currentRay = raycasts[ rayIndex ];
			g_game->m_world->RaycastVsWorld( currentRay );

			if( currentRay.m_didImpact )
			{
				float rayDotNormal = DotProduct3D( currentRay.m_rayFwdNormal, currentRay.m_impactNormal );
				if( rayDotNormal < 0.f && currentRay.m_implactDist < closestImpactDist )
				{
					closestImpactDist = currentRay.m_implactDist;
					closestImpactRay = currentRay;
				}
			}

			if( g_game->m_entityDebug )
			{
				DebugAddWorldArrow( currentRay.m_rayStartPos, currentRay.m_impactPos, 0.01f, 0.f, Rgba8::GREEN, Rgba8::GREEN, DebugRenderMode::X_RAY );
			}
		}

		if( closestImpactDist == FLT_MAX )
		{
			m_position += remainingDisplacement;
			remainingDistance -= remainingDistance;
			continue;
		}

		Vec3 movementDirection = remainingDisplacement.GetNormalized();
		float movementDist = closestImpactDist - ENTITY_COLLISION_SKIN;
		Vec3 movementAmt = movementDirection * movementDist;

		m_position += movementAmt;
		remainingDisplacement -= movementAmt;
		remainingDisplacement -= DotProduct3D( remainingDisplacement, closestImpactRay.m_impactNormal ) * closestImpactRay.m_impactNormal;
		remainingDistance = remainingDisplacement.GetLength();
		m_velocity -= DotProduct3D( m_velocity, closestImpactRay.m_impactNormal ) * closestImpactRay.m_impactNormal;
		hitCount++;
	}
}
