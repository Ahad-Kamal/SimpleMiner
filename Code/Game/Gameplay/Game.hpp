#pragma once
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/Vertex.hpp"


//-----------------------------------------------------------------------------------------------
class Game;
class App;
class Camera;
class Entity;
class Clock;
class Player;
class Prop;
class BitmapFont;
class BillboardText;
class SpriteSheet;
class World;

//-----------------------------------------------------------------------------------------------
extern Game* g_game;
extern RandomNumberGenerator* g_rng;
extern SpriteSheet* g_terrainSpriteSheet;
extern BitmapFont* g_bitmapFont;

//-----------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();
	void Startup();
	void Update();
	void Render() const;
	void Shutdown();

	void SetGameMusicSpeed( float speed );

private:
	void UpdateStates();
	void UpdateAttractMode( float deltaSeconds );
	void RenderAttractMode() const;

	void UpdateEntities( float deltaSeconds );
	void RenderEntities() const;

	void UpdateKeyboardInput();
	void UpdateControllerInput();

	void InitializeStartTriangleVerts();
	void AddDebugObjects();
	void DeleteGarbageEntities();

	void AddCommandsToDevConsole();
	void AddControlsToDevConsole();

	void CreateCube( Prop* cube );
	void CreateGrid();
	void ObjTesting();

public:
	World*		m_world = nullptr;
	//Player*		m_player = nullptr;
	Prop*		m_grid = nullptr;

	Camera*		m_worldCamera;
	Camera*		m_screenCamera;

	Clock*		m_gameClock;

	GameState	m_currentState = GAME_STATE_INVALID;
	GameState	m_nextState = GAME_STATE_ATTRACT;

	bool m_debugDraw = false;
	bool m_deactivateAll = false;

private:
	Vertex m_startVerts[ 3 ];
	float m_startAlpha = 255.f;
	float m_time = 0.f;
	Rgba8 m_clearColor = Rgba8( 0, 0, 0, 1 );
	SoundPlaybackID m_music;
};