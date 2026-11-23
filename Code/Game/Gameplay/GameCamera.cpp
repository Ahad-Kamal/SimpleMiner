#include "Game/Gameplay/GameCamera.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/MathUtils.hpp"


//-----------------------------------------------------------------------------------------------
GameCamera::GameCamera( Player* player )
	: m_player( player )
{
	m_worldCamera = g_game->m_worldCamera;

	Vec3 playerPosition = m_player->m_position;
	m_cameraPosition = Vec3( playerPosition.x, playerPosition.y, playerPosition.z + PLAYER_EYE_HEIGHT );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::Update()
{
	if( g_engine->m_input->WasKeyJustPressed( 'C' ) )
	{
		CycleCameraModes();
	}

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
	m_cameraPosition = Vec3( playerPosition.x, playerPosition.y, playerPosition.z + PLAYER_EYE_HEIGHT );

	m_worldCamera->SetPosition( m_cameraPosition );
	m_worldCamera->SetOrientation( m_player->m_orientation );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateOverShoulder()
{
	Vec3 playerPosition = m_player->m_position;
	Vec3 playerCenter = Vec3( playerPosition.x, playerPosition.y, playerPosition.z + PLAYER_CENTER_HEIGHT );
	EulerAngles playerOrientation = m_player->m_orientation;

	Vec3 behindVector = -playerOrientation.GetForwardDir_IFwd_JLeft_KUp();
	behindVector.Normalize();
	m_cameraPosition = MoveCameraPositionOutOfGeo( playerCenter, behindVector, m_thirdPOVDistance );

	m_worldCamera->SetPosition( m_cameraPosition );
	m_worldCamera->SetOrientation( playerOrientation );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateSpectator()
{
	m_cameraPosition += m_cameraVelocity;
	m_cameraVelocity = Vec3();

	m_worldCamera->SetPosition( m_cameraPosition );
	m_worldCamera->SetOrientation( m_player->m_orientation );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateSpectatorXY()
{
	m_cameraVelocity.z = 0.f;
	m_cameraPosition += m_cameraVelocity;
	m_cameraVelocity = Vec3();

	m_worldCamera->SetPosition( m_cameraPosition );
	m_worldCamera->SetOrientation( m_player->m_orientation );
}

//-----------------------------------------------------------------------------------------------
void GameCamera::UpdateIndependent()
{

}

//-----------------------------------------------------------------------------------------------
std::string GameCamera::GetCameraModeAsString()
{
	switch( m_cameraMode )
	{
		case CameraMode::FIRST_PERSON:
			return "First Person";

		case CameraMode::OVER_SHOULDER:
			return "Over Shoulder";

		case CameraMode::SPECTATOR:
			return "Spectator";

		case CameraMode::SPECTATOR_XY:
			return "Spectator XY";

		case CameraMode::INDEPENDENT:
			return "Independent";
	}

	return "";
}

//-----------------------------------------------------------------------------------------------
void GameCamera::CycleCameraModes()
{
	switch( m_cameraMode )
	{
		case CameraMode::FIRST_PERSON:
			m_cameraMode = CameraMode::OVER_SHOULDER;
			g_game->m_entityDebug = true;
			m_player->m_lockRaycast = false;
			m_player->m_drawRaycast = false;
			break;

		case CameraMode::OVER_SHOULDER:
			m_cameraMode = CameraMode::SPECTATOR;
			g_game->m_entityDebug = true;
			m_player->m_lockRaycast = true;
			m_player->m_drawRaycast = true;
			break;

		case CameraMode::SPECTATOR:
			m_cameraMode = CameraMode::SPECTATOR_XY;
			g_game->m_entityDebug = true;
			m_player->m_lockRaycast = true;
			m_player->m_drawRaycast = true;
			break;

		case CameraMode::SPECTATOR_XY:
			m_cameraMode = CameraMode::INDEPENDENT;
			g_game->m_entityDebug = true;
			m_player->m_lockRaycast = false;
			m_player->m_drawRaycast = true;
			break;

		case CameraMode::INDEPENDENT:
			m_cameraMode = CameraMode::FIRST_PERSON;
			g_game->m_entityDebug = false;
			m_player->m_lockRaycast = false;
			m_player->m_drawRaycast = false;
			break;
	}
}

//-----------------------------------------------------------------------------------------------
Vec3 GameCamera::MoveCameraPositionOutOfGeo( Vec3 const& rayStart, Vec3 const& rayFwdNormal, float rayDistance )
{
	if( m_player->m_physicsMode == PhysicsMode::NO_CLIP )
	{
		return rayStart + ( rayFwdNormal * rayDistance );
	}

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