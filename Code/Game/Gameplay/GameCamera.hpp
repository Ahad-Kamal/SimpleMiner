#pragma once
#include "Engine/Math/Vec3.hpp"


//-----------------------------------------------------------------------------------------------
class Player;
class Camera;

//-----------------------------------------------------------------------------------------------
enum class CameraMode
{
	FIRST_PERSON,
	OVER_SHOULDER,
	SPECTATOR,
	SPECTATOR_XY,
	INDEPENDENT
};

//-----------------------------------------------------------------------------------------------
class GameCamera
{
public:
	GameCamera() = delete;
	GameCamera( Player* player );

	void Update();

	void UpdateFirstPerson();
	void UpdateOverShoulder();
	void UpdateSpectator();
	void UpdateSpectatorXY();
	void UpdateIndependent();

private:
	void CycleCameraModes();
	Vec3 MoveCameraPositionOutOfGeo( Vec3 const& rayStart, Vec3 const& rayFwdNormal, float rayDistance );

public:
	Player* m_player;
	CameraMode m_cameraMode = CameraMode::FIRST_PERSON;
	Camera* m_worldCamera;

	Vec3 m_cameraVelocity;

private:
	Vec3 m_cameraPosition;
	float m_thirdPOVDistance = 5.f;
};