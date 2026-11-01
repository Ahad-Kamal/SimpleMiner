#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entity.hpp"
#include "Game/Gameplay/Chunk.hpp"
#include "Game/Gameplay/World.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
Player::Player( Vec3 const& startingPosition, EulerAngles orientation )
	: Entity( g_game, startingPosition )
{
	m_orientation = orientation;
	m_position = startingPosition;
	m_owner = m_game->m_world;
}

//-----------------------------------------------------------------------------------------------
Player::~Player()
{

}

//-----------------------------------------------------------------------------------------------
void Player::Update( [[maybe_unused]] float deltaSeconds )
{
	float systemDeltaSeconds = static_cast<float>( Clock::GetSystemClock().GetDeltaSeconds() );
	m_position += m_velocity;

	if( g_game->m_currentState == GAME_STATE_PLAY )
	{
		KeyboardControls( systemDeltaSeconds );
		ControllerControls( systemDeltaSeconds );
	}

	g_game->m_worldCamera->SetPosition( m_position );
	g_game->m_worldCamera->SetOrientation( m_orientation );

	// Debug Basis
	Vec3 forwardVector = GetModelToWorldTransform().GetIBasis3D().GetNormalized();
	Vec3 basisPos = m_position + ( forwardVector * 50.f );

	Vec3 xArrowMid = Vec3( basisPos.x + 0.9f, basisPos.y, basisPos.z );
	Vec3 xArrowEnd = Vec3( basisPos.x + 1.25f, basisPos.y, basisPos.z );
	Vec3 yArrowMid = Vec3( basisPos.x, basisPos.y + 0.9f, basisPos.z );
	Vec3 yArrowEnd = Vec3( basisPos.x, basisPos.y + 1.25f, basisPos.z );
	Vec3 zArrowMid = Vec3( basisPos.x, basisPos.y, basisPos.z + 0.9f );
	Vec3 zArrowEnd = Vec3( basisPos.x, basisPos.y, basisPos.z + 1.25f );

	m_debugVertices.clear();
	AddVertsForArrow3D( m_debugVertices, basisPos, xArrowMid, xArrowEnd, 0.25f, 32, Rgba8::RED, Rgba8::RED );
	AddVertsForArrow3D( m_debugVertices, basisPos, yArrowMid, yArrowEnd, 0.25f, 32, Rgba8::GREEN, Rgba8::GREEN );
	AddVertsForArrow3D( m_debugVertices, basisPos, zArrowMid, zArrowEnd, 0.25f, 32, Rgba8::BLUE, Rgba8::BLUE );
}

//-----------------------------------------------------------------------------------------------
void Player::Render() const
{
	g_engine->m_render->BindDefaultShader();
	g_engine->m_render->RenderSetup();
	g_engine->m_render->ChangeDepthMode( DepthMode::READ_ONLY_ALWAYS );
	g_engine->m_render->DrawVertexArray( m_debugVertices );
	g_engine->m_render->ChangeDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
}

//-----------------------------------------------------------------------------------------------
void Player::MineBlock()
{
	// Get Chunk
	IntVec3 playerGlobalCoords = IntVec3( static_cast<int>( round( m_position.x ) ), static_cast<int>( round( m_position.y ) ), static_cast<int>( round( m_position.z ) ) );
	IntVec2 playerChunkCoords = GetChunkCoords( playerGlobalCoords );
	Chunk* currentChunk = m_owner->m_activeChunks.at( playerChunkCoords );
	
	// Create Block Iterator
	int currentBlockIndex = GlobalCoordsToIndex( playerGlobalCoords );
	BlockIterator blockIter = BlockIterator( currentChunk, currentBlockIndex );
	
	// Check downwards for the nearest not Air chunk
	Block* block = blockIter.GetBlock();
	while( block->m_type == BlockType::AIR )
	{
		blockIter = blockIter.GetBelowNeighbor();
		block = blockIter.GetBlock();
	}

	currentChunk->RemoveBlock( blockIter.m_blockIndex );
}

//-----------------------------------------------------------------------------------------------
void Player::AddBlock()
{
	// Get Chunk
	IntVec3 playerGlobalCoords = IntVec3( static_cast<int>( round( m_position.x ) ), static_cast<int>( round( m_position.y ) ), static_cast<int>( round( m_position.z ) ) );
	IntVec2 playerChunkCoords = GetChunkCoords( playerGlobalCoords );
	Chunk* currentChunk = m_owner->m_activeChunks.at( playerChunkCoords );

	// Create Block Iterator
	int currentBlockIndex = GlobalCoordsToIndex( playerGlobalCoords );
	BlockIterator blockIter = BlockIterator( currentChunk, currentBlockIndex );

	Block* block = blockIter.GetBlock();
	// Check below
	if( block->m_type == BlockType::AIR )
	{
		blockIter = blockIter.GetBelowNeighbor();
		block = blockIter.GetBlock();
		while( block->m_type == BlockType::AIR )
		{
			blockIter = blockIter.GetBelowNeighbor();
			block = blockIter.GetBlock();
		}

		blockIter = blockIter.GetAboveNeighbor();
		block = blockIter.GetBlock();
	}
	// Check above
	else
	{
		blockIter = blockIter.GetAboveNeighbor();
		block = blockIter.GetBlock();
		while( block->m_type != BlockType::AIR )
		{
			blockIter = blockIter.GetAboveNeighbor();
			block = blockIter.GetBlock();
		}
	}

	currentChunk->AddBlock( blockIter.m_blockIndex, m_blockToAdd );
}

//-----------------------------------------------------------------------------------------------
void Player::KeyboardControls( float deltaSeconds )
{
	Vec3 forwardVector = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	float speedFactor = 4.f;

	if( g_engine->m_input->IsKeyDown( KEYCODE_SHIFT ) )
	{
		speedFactor *= 20.f;
	}

	m_velocity = Vec3();

	// Left and Right
	if( g_engine->m_input->IsKeyDown( 'A' ) )
	{
		m_velocity.x += forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;

	}
	if( g_engine->m_input->IsKeyDown( 'D' ) )
	{
		m_velocity.x -= forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;
	}

	// Forward and Back
	if( g_engine->m_input->IsKeyDown( 'W' ) )
	{
		m_velocity.x += forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z += forwardVector.z * deltaSeconds * speedFactor;
	}
	if( g_engine->m_input->IsKeyDown( 'S' ) )
	{
		m_velocity.x -= forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z -= forwardVector.z * deltaSeconds * speedFactor;
	}

	// Up and Down
	if( g_engine->m_input->IsKeyDown( 'Q' ) )
	{
		m_velocity.z += deltaSeconds * speedFactor;
	}
	if( g_engine->m_input->IsKeyDown( 'E' ) )
	{
		m_velocity.z -= deltaSeconds * speedFactor;
	}

	// Yaw
	if( g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_yawDegrees -= g_engine->m_input->m_cursorState.m_cursorClientDelta.x * 0.075f;
	}

	// Pitch
	if( g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_pitchDegrees += g_engine->m_input->m_cursorState.m_cursorClientDelta.y * 0.075f;
		m_orientation.m_pitchDegrees = GetClamped( m_orientation.m_pitchDegrees, -85.f, 85.f );
	}

	//// Reset
	//if( g_engine->m_input->WasKeyJustPressed( 'H' ) )
	//{
	//	m_position = Vec3();
	//	m_velocity = Vec3();
	//	m_orientation = EulerAngles();
	//}

	// Mine Block
	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) )
	{
		MineBlock();
	}
	// Add Block
	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_RIGHT_MOUSE ) )
	{
		AddBlock();
	}
	// Change Block
	if( g_engine->m_input->WasKeyJustPressed( '1' ) )
	{
		m_blockToAdd = BlockType::GLOWSTONE;
	}
	if( g_engine->m_input->WasKeyJustPressed( '2' ) )
	{
		m_blockToAdd = BlockType::COBBLESTONE;
	}
	if( g_engine->m_input->WasKeyJustPressed( '3' ) )
	{
		m_blockToAdd = BlockType::CHISELED_BRICK;
	}
}

//-----------------------------------------------------------------------------------------------
void Player::ControllerControls( float deltaSeconds )
{
	XboxController const& controller = g_engine->m_input->m_controllers[ 0 ];
	Vec3 forwardVector = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	float speedFactor = 5.f;

	if( controller.GetButton( XboxButtonID::A ).m_isPressed )
	{
		speedFactor *= 10.f;
	}

	// Yaw
	if( g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_yawDegrees -= controller.GetRightStick().GetPosition().x * 0.125f;
	}

	// Pitch
	if( g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_pitchDegrees -= controller.GetRightStick().GetPosition().y * 0.125f;
		m_orientation.m_pitchDegrees = GetClamped( m_orientation.m_pitchDegrees, -85.f, 85.f );
	}

	// Roll
	if( controller.GetLeftTrigger() )
	{
		m_orientation.m_rollDegrees += 90.f * deltaSeconds;
		m_orientation.m_rollDegrees = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );
	}
	if( controller.GetRightTrigger() )
	{
		m_orientation.m_rollDegrees -= 90.f * deltaSeconds;
		m_orientation.m_rollDegrees = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );
	}

	// Up and Down
	if( controller.GetButton( XboxButtonID::RIGHT_BUMPER ).m_isPressed )
	{
		m_velocity.z += deltaSeconds * speedFactor;
	}
	if( controller.GetButton( XboxButtonID::LEFT_BUMPER ).m_isPressed )
	{
		m_velocity.z -= deltaSeconds * speedFactor;
	}

	// Left and Right
	if( controller.GetLeftStick().GetPosition().x > 0.5f )
	{
		m_velocity.x += forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;

	}
	if( controller.GetLeftStick().GetPosition().x < -0.5f )
	{
		m_velocity.x -= forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;
	}

	// Forward and Back
	if( controller.GetLeftStick().GetPosition().y > 0.5f )
	{
		m_velocity.x += forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z += forwardVector.z * deltaSeconds * speedFactor;
	}
	if( controller.GetLeftStick().GetPosition().y < -0.5f ) 
	{
		m_velocity.x -= forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z -= forwardVector.z * deltaSeconds * speedFactor;
	}

	if( controller.GetButton( XboxButtonID::START ).m_isPressed && ! controller.GetButton( XboxButtonID::START ).m_wasPressedLastFrame )
	{
		m_position = Vec3();
		m_velocity = Vec3();
		m_orientation = EulerAngles();
	}
}

