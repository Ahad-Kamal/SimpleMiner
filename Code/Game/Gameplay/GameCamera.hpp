#pragma once


//-----------------------------------------------------------------------------------------------
class Player;
class Camera;
struct Vec3;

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
	Vec3 MoveCameraPositionOutOfGeo( Vec3 const& rayStart, Vec3 const& rayFwdNormal, float rayDistance );

public:
	Player* m_player;
	CameraMode m_cameraMode = CameraMode::OVER_SHOULDER;
	Camera* m_worldCamera;

private:
	float m_thirdPOVDistance = 5.f;
};