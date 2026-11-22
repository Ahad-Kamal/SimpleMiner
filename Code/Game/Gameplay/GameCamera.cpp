#include "Game/Gameplay/GameCamera.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/MathUtils.hpp"


//-----------------------------------------------------------------------------------------------
GameCamera::GameCamera( Player* player )
	: m_player( player )
{
	m_worldCamera = g_game->m_worldCamera;
}

//-----------------------------------------------------------------------------------------------
void GameCamera::Update()
{
	switch( m_cameraMode )
	{
		case CameraMode::FIRST_PERSON:
			UpdateFirstPerson();
			break;

		case CameraMode::OVER_SHOULDER:
			UpdateOverShoulder();
			break;

		case CameraMode::SPECTATOR:
			UpdateSpectator();
			break;

		case CameraMode::SPECTATOR_XY:
			UpdateSpectatorXY();
			break;

		case CameraMode::INDEPENDENT:
			UpdateIndependent();
			break;
	}		
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateFirstPerson()
{
	Vec3 playerPosition = m_player->m_position;
	m_player->m_physicsBody.SetCenter( Vec3( playerPosition.x, playerPosition.y, playerPosition.z + ( PLAYER_HEIGHT * 0.5f ) ) );

	m_worldCamera->SetPosition( Vec3( playerPosition.x, playerPosition.y, playerPosition.z + PLAYER_EYE_HEIGHT ) );
	m_worldCamera->SetOrientation( m_player->m_orientation );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateOverShoulder()
{
	Vec3 playerPosition = m_player->m_position;
	Vec3 playerCenter = Vec3( playerPosition.x, playerPosition.y, playerPosition.z + PLAYER_CENTER_HEIGHT );
	EulerAngles playerOrientation = m_player->m_orientation;
	m_player->m_physicsBody.SetCenter( Vec3( playerPosition.x, playerPosition.y, playerPosition.z + ( PLAYER_HEIGHT * 0.5f ) ) );

	Vec3 behindVector = -playerOrientation.GetForwardDir_IFwd_JLeft_KUp();
	behindVector.Normalize();
	Vec3 cameraPosition = MoveCameraPositionOutOfGeo( playerCenter, behindVector, m_thirdPOVDistance );

	m_worldCamera->SetPosition( cameraPosition );
	m_worldCamera->SetOrientation( playerOrientation );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateSpectator()
{

}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateSpectatorXY()
{

}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateIndependent()
{

}

//-----------------------------------------------------------------------------------------------
Vec3 GameCamera::MoveCameraPositionOutOfGeo( Vec3 const& rayStart, Vec3 const& rayFwdNormal, float rayDistance )
{
	GameRaycastResult raycast;
	raycast.m_rayStartPos = rayStart;
	raycast.m_rayFwdNormal = rayFwdNormal;
	raycast.m_rayMaxLength = rayDistance;
	
	g_game->m_world->RaycastVsWorld( raycast );
	Vec3 cameraPos = raycast.m_impactPos;

	if( raycast.m_didImpact )
	{
		if( raycast.m_impactNormal == Vec3( 0.f, 0.f, 1.f ) || raycast.m_impactNormal == Vec3( 0.f, 0.f, -1.f ) )
		{
			cameraPos += ( -rayFwdNormal * CAMERA_COLLISION_SKIN );
		}
		else
		{
			Vec3 rayLeft = rayFwdNormal.GetRotated90DegreesAboutZ();
			if( DotProduct3D( raycast.m_impactNormal, rayLeft ) < 0.f )
			{
				cameraPos += ( -rayLeft * CAMERA_COLLISION_SKIN );
			}
			else if( DotProduct3D( raycast.m_impactNormal, rayLeft ) > 0.f )
			{
				cameraPos += ( rayLeft * CAMERA_COLLISION_SKIN );
			}
		}
	}
	
	return cameraPos;
}