#pragma once
#include "Engine/Audio/AudioSystem.hpp"


//-----------------------------------------------------------------------------------------------
struct Vec2;
struct Rgba8;

//-----------------------------------------------------------------------------------------------
enum GameState
{
	GAME_STATE_INVALID = -1,
	GAME_STATE_ATTRACT,
	GAME_STATE_PLAY
};

//-----------------------------------------------------------------------------------------------
constexpr char FUNCTION_KEY_1 = 'p';
constexpr char FUNCTION_KEY_8 = 'w';
constexpr float WORLD_SIZE_X = 2.f;
constexpr float WORLD_SIZE_Y = 2.f;
constexpr float WORLD_SIZE_Z = 2.f;
constexpr float WORLD_VIEW_SIZE_X = 2.f;
constexpr float WORLD_VIEW_SIZE_Y = 2.f;
constexpr float SCREEN_SIZE_X = 1600.f;
constexpr float SCREEN_SIZE_Y = 800.f;
constexpr float WORLD_CENTER_X = WORLD_SIZE_X / 2.f;
constexpr float WORLD_CENTER_Y = WORLD_SIZE_Y / 2.f;
constexpr float WORLD_CENTER_Z = WORLD_SIZE_Z / 2.f;
constexpr float SCREEN_CENTER_X = SCREEN_SIZE_X / 2.f;
constexpr float SCREEN_CENTER_Y = SCREEN_SIZE_Y / 2.f;
constexpr float DEBUG_LINE_THICKNESS = 0.2f;

//-----------------------------------------------------------------------------------------------
constexpr int BITS_X = 4;
constexpr int BITS_Y = 4;
constexpr int BITS_Z = 7;
constexpr int CHUNK_MAX_X = 1 << BITS_X;
constexpr int CHUNK_MAX_Y = 1 << BITS_Y;
constexpr int CHUNK_MAX_Z = 1 << BITS_Z;
constexpr int MASK_X = ( 1 << BITS_X ) - 1;
constexpr int MASK_Y = ( ( 1 << BITS_Y ) - 1 ) << BITS_X;
constexpr int MASK_Z = ( ( 1 << BITS_Y ) - 1 ) << ( BITS_X + BITS_Y );

//-----------------------------------------------------------------------------------------------
extern SoundID audio_music;
extern SoundID audio_selectSound;
extern SoundID audio_testSound;

//-----------------------------------------------------------------------------------------------
void CreateSounds();