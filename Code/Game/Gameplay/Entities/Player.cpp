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
#include "Engine/Core/DebugRender.hpp"


//-----------------------------------------------------------------------------------------------
Player::Player( Vec3 const& startingPosition, EulerAngles orientation )
	: Entity( g_game, startingPosition )
	, m_gameCamera( GameCamera( this ) )
{
	m_orientation = orientation;
	m_position = startingPosition;
	m_owner = m_game->m_world;

	Vec3 mins = Vec3( m_position.x - PLAYER_HALF_WIDTH, m_position.y - PLAYER_HALF_WIDTH, m_position.z );
	Vec3 maxs = Vec3( m_position.x + PLAYER_HALF_WIDTH, m_position.y + PLAYER_HALF_WIDTH, m_position.z + PLAYER_HEIGHT );
	m_physicsBody = AABB3( mins, maxs );

	m_color = Rgba8::CYAN;
}

//-----------------------------------------------------------------------------------------------
Player::~Player()
{

}

//-----------------------------------------------------------------------------------------------
void Player::Update( [[maybe_unused]] float deltaSeconds )
{
	// Physics
	float systemDeltaSeconds = static_cast<float>( Clock::GetSystemClock().GetDeltaSeconds() );
	if( m_physicsMode == PhysicsMode::WALKING )
	{
		UpdatePhysics( deltaSeconds );
		m_isGrounded = UpdateIsGrounded( deltaSeconds );
	}
	else if( m_physicsMode == PhysicsMode::FLYING )
	{
		m_isGrounded = false;
		UpdatePhysics( deltaSeconds );
	}
	else
	{
		m_velocity += m_acceleration * deltaSeconds;
		m_position += m_velocity;
		m_acceleration = Vec3();

		m_isGrounded = false;
	}
	m_physicsBody.SetCenter( Vec3( m_position.x, m_position.y, m_position.z + ( PLAYER_HEIGHT * 0.5f ) ) );

	// Camera
	m_gameCamera.Update();

	// Raycast
	if( !m_lockRaycast )
	{
		m_rayPosition = Vec3( m_position.x, m_position.y, m_position.z + PLAYER_EYE_HEIGHT );
		m_rayOrientation = m_orientation;
	}

	GameRaycastResult result = m_owner->RaycastVsWorld( m_rayPosition, m_rayOrientation.GetForwardDir_IFwd_JLeft_KUp().GetNormalized(), 100.f );
	Vec3 impactPos = result.m_impactPos;
	Vec3 roundedImpactPos = Vec3(
		(float)RoundDownToInt( impactPos.x - result.m_impactNormal.x * 0.001f ),
		(float)RoundDownToInt( impactPos.y - result.m_impactNormal.y * 0.001f ),
		(float)RoundDownToInt( impactPos.z - result.m_impactNormal.z * 0.001f )
	);
	AABB3 block = AABB3( roundedImpactPos.x, roundedImpactPos.y, roundedImpactPos.z, roundedImpactPos.x + 1.f, roundedImpactPos.y + 1.f, roundedImpactPos.z + 1.f );

	// Verts
	m_debugVertices.clear();
	if( m_physicsMode != PhysicsMode::NO_CLIP )
	{
		AddVertsForCube( m_debugVertices, block, Rgba8( 255, 255, 255, 100 ) );
	}
	if( m_drawRaycast )
	{
		AddVertsForCylinder3D( m_debugVertices, result.m_rayStartPos, result.m_impactPos, 0.02f, 16, Rgba8::BLUE );
		AddVertsForArrow3D( m_debugVertices, result.m_impactPos, result.m_impactPos + ( result.m_impactNormal * 0.75f ), 0.1f, 16 );
	}
	m_vertices.clear();
	if( m_game->m_entityDebug )
	{
		AddVertsForPlayer();
	}

	// Debug
	UpdateDebug();
	
	// Get Block
	if( result.m_blockIter.IsValid() )
	{
		m_hoveredBlock = result.m_blockIter;
	}

	// Controls
	if( g_game->m_currentState == GAME_STATE_PLAY )
	{
		KeyboardControls( systemDeltaSeconds );
		//ControllerControls( systemDeltaSeconds );
	}	
}

//-----------------------------------------------------------------------------------------------
void Player::Render() const
{
	g_engine->m_render->BindDefaultShader();
	g_engine->m_render->RenderSetup( nullptr, BlendMode::ALPHA );

	g_engine->m_render->DrawVertexArray( m_vertices );
	g_engine->m_render->DrawVertexArray( m_debugVertices );

	g_engine->m_render->ChangeDepthMode( DepthMode::READ_ONLY_ALWAYS );
	g_engine->m_render->DrawVertexArray( m_debugBasisVerts );
	g_engine->m_render->ChangeDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
}

//-----------------------------------------------------------------------------------------------
void Player::MineBlock()
{
	if( !m_hoveredBlock.IsValid() )
	{
		return;
	}

	if( m_hoveredBlock.GetBlock()->GetIsSolid() )
	{
		m_hoveredBlock.m_chunk->RemoveBlock( m_hoveredBlock.m_blockIndex );
	}
	else
	{
		BlockIterator belowNeighbor = m_hoveredBlock.GetBelowNeighbor();
		if( belowNeighbor.IsValid() && belowNeighbor.GetBlock()->GetIsSolid() )
		{
			belowNeighbor.m_chunk->RemoveBlock( belowNeighbor.m_blockIndex );
		}
	}

}

//-----------------------------------------------------------------------------------------------
void Player::AddBlock()
{
	if( !m_hoveredBlock.IsValid() )
	{
		return;
	}

	if( !m_hoveredBlock.GetBlock()->GetIsSolid() )
	{
		m_hoveredBlock.m_chunk->AddBlock( m_hoveredBlock.m_blockIndex, m_blockToAdd );
	}
	else
	{
		BlockIterator aboveNeighbor = m_hoveredBlock.GetAboveNeighbor();
		if( aboveNeighbor.IsValid() && !aboveNeighbor.GetBlock()->GetIsSolid() )
		{
			aboveNeighbor.m_chunk->AddBlock( aboveNeighbor.m_blockIndex, m_blockToAdd );
		}
	}
}

//-----------------------------------------------------------------------------------------------
BlockType Player::GetBlockType() const
{
	return m_blockToAdd;
}

//-----------------------------------------------------------------------------------------------
void Player::KeyboardControls( [[maybe_unused]] float deltaSeconds )
{
	InputSystem* input = g_engine->m_input;
	float speedFactor = PLAYER_SPEED;

	// Movement
	if( input->IsKeyDown( KEYCODE_SHIFT ) )
	{
		speedFactor *= PLAYER_SPRINT_SPEED_MULTIPLIER;
	}

	Vec3 forwardVector = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	if( m_gameCamera.m_cameraMode == CameraMode::SPECTATOR || m_gameCamera.m_cameraMode == CameraMode::SPECTATOR_XY )
	{
		CameraMovement( deltaSeconds, forwardVector, speedFactor );
	}
	else if( m_physicsMode == PhysicsMode::FLYING || m_physicsMode == PhysicsMode::NO_CLIP )
	{
		FreeFlyMovement( deltaSeconds, forwardVector, speedFactor );
	}
	else if( m_physicsMode == PhysicsMode::WALKING )
	{
		RegularMovement( deltaSeconds, forwardVector, speedFactor );
	}

	// Yaw
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_yawDegrees -= input->m_cursorState.m_cursorClientDelta.x * 0.075f;
	}

	// Pitch
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_pitchDegrees += input->m_cursorState.m_cursorClientDelta.y * 0.075f;
		m_orientation.m_pitchDegrees = GetClamped( m_orientation.m_pitchDegrees, -85.f, 85.f );
	}

	// Mine Block
	if( input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) )
	{
		MineBlock();
	}
	// Add Block
	if( input->WasKeyJustPressed( KEYCODE_RIGHT_MOUSE ) )
	{
		AddBlock();
	}
	// Change Block
	if( input->WasKeyJustPressed( '1' ) )
	{
		m_blockToAdd = BlockType::GLOWSTONE;
	}
	if( input->WasKeyJustPressed( '2' ) )
	{
		m_blockToAdd = BlockType::COBBLESTONE;
	}
	if( input->WasKeyJustPressed( '3' ) )
	{
		m_blockToAdd = BlockType::CHISELED_BRICK;
	}

	// Cycle Modes
	if( input->WasKeyJustPressed( 'V' ) )
	{
		CycleMovementModes();
	}

	// Lock Raycast
	//if( input->WasKeyJustPressed( ' ' ) )
	//{
	//	m_lockRaycast = !m_lockRaycast;
	//}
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

//-----------------------------------------------------------------------------------------------
void Player::CycleMovementModes()
{
	switch( m_physicsMode )
	{
		case PhysicsMode::WALKING:
			m_physicsMode = PhysicsMode::FLYING;
			break;

		case PhysicsMode::FLYING:
			m_physicsMode = PhysicsMode::NO_CLIP;
			break;

		case PhysicsMode::NO_CLIP:
			m_physicsMode = PhysicsMode::WALKING;
			break;
	}
}

//-----------------------------------------------------------------------------------------------
void Player::FreeFlyMovement( [[maybe_unused]] float deltaSeconds, Vec3 const& forwardVector, float speedFactor )
{
	InputSystem* input = g_engine->m_input;
	m_velocity = Vec3();

	if( m_physicsMode == PhysicsMode::FLYING )
	{
		speedFactor *= 10.f;
	}

	// Left and Right
	if( input->IsKeyDown( 'A' ) )
	{
		Vec3 direction = Vec3( forwardVector.GetRotated90DegreesAboutZ().x, forwardVector.GetRotated90DegreesAboutZ().y, 0.f );
		MoveInDirection( direction, speedFactor );

	}
	if( input->IsKeyDown( 'D' ) )
	{
		Vec3 direction = Vec3( -forwardVector.GetRotated90DegreesAboutZ().x, -forwardVector.GetRotated90DegreesAboutZ().y, 0.f );
		MoveInDirection( direction, speedFactor );
	}

	// Forward and Back
	if( input->IsKeyDown( 'W' ) )
	{
		Vec3 direction = Vec3( forwardVector.x, forwardVector.y, forwardVector.z );
		MoveInDirection( direction, speedFactor );
	}
	if( input->IsKeyDown( 'S' ) )
	{
		Vec3 direction = Vec3( -forwardVector.x, -forwardVector.y, -forwardVector.z );
		MoveInDirection( direction, speedFactor );
	}

	// Up and Down
	if( input->IsKeyDown( 'Q' ) )
	{
		Vec3 direction = Vec3( 0.f, 0.f, forwardVector.z );
		MoveInDirection( direction, speedFactor );
	}
	if( input->IsKeyDown( 'E' ) )
	{
		Vec3 direction = Vec3( 0.f, 0.f, -forwardVector.z );
		MoveInDirection( direction, speedFactor );
	}
}

//-----------------------------------------------------------------------------------------------
void Player::RegularMovement( [[maybe_unused]] float deltaSeconds, Vec3 const& forwardVector, float speedFactor )
{
	InputSystem* input = g_engine->m_input;

	// Left and Right
	if( input->IsKeyDown( 'A' ) )
	{
		Vec3 direction = Vec3( forwardVector.GetRotated90DegreesAboutZ().x, forwardVector.GetRotated90DegreesAboutZ().y, 0.f );
		MoveInDirection( direction, speedFactor );
	}
	if( input->IsKeyDown( 'D' ) )
	{
		Vec3 direction = Vec3( -forwardVector.GetRotated90DegreesAboutZ().x, -forwardVector.GetRotated90DegreesAboutZ().y, 0.f );
		MoveInDirection( direction, speedFactor );
	}

	// Forward and Back
	if( input->IsKeyDown( 'W' ) )
	{
		Vec3 direction = Vec3( forwardVector.x, forwardVector.y, 0.f );
		MoveInDirection( direction, speedFactor );
	}
	if( input->IsKeyDown( 'S' ) )
	{
		Vec3 direction = Vec3( -forwardVector.x, -forwardVector.y, 0.f );
		MoveInDirection( direction, speedFactor );
	}

	// Jumping
	if( input->WasKeyJustPressed( KEYCODE_SPACE ) )
	{
		if( m_isGrounded )
		{
			AddImpulse( Vec3( 0.f, 0.f, PLAYER_JUMP_HEIGHT ) );
			m_isGrounded = false;
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Player::CameraMovement( float deltaSeconds, Vec3 const& forwardVector, float speedFactor )
{
	InputSystem* input = g_engine->m_input;

	if( m_physicsMode == PhysicsMode::FLYING )
	{
		speedFactor *= 10.f;
	}

	// Left and Right
	if( input->IsKeyDown( 'A' ) )
	{
		Vec3 direction = Vec3( forwardVector.GetRotated90DegreesAboutZ().x, forwardVector.GetRotated90DegreesAboutZ().y, 0.f ).GetNormalized();
		m_gameCamera.m_cameraVelocity += direction * speedFactor * deltaSeconds;

	}
	if( input->IsKeyDown( 'D' ) )
	{
		Vec3 direction = Vec3( -forwardVector.GetRotated90DegreesAboutZ().x, -forwardVector.GetRotated90DegreesAboutZ().y, 0.f ).GetNormalized();
		m_gameCamera.m_cameraVelocity += direction * speedFactor * deltaSeconds;
	}

	// Forward and Back
	if( input->IsKeyDown( 'W' ) )
	{
		Vec3 direction = Vec3( forwardVector.x, forwardVector.y, forwardVector.z ).GetNormalized();
		m_gameCamera.m_cameraVelocity += direction * speedFactor * deltaSeconds;
	}
	if( input->IsKeyDown( 'S' ) )
	{
		Vec3 direction = Vec3( -forwardVector.x, -forwardVector.y, -forwardVector.z ).GetNormalized();
		m_gameCamera.m_cameraVelocity += direction * speedFactor * deltaSeconds;
	}

	// Up and Down
	if( input->IsKeyDown( 'Q' ) )
	{
		Vec3 direction = Vec3( 0.f, 0.f, forwardVector.z ).GetNormalized();
		m_gameCamera.m_cameraVelocity += direction * speedFactor * deltaSeconds;
	}
	if( input->IsKeyDown( 'E' ) )
	{
		Vec3 direction = Vec3( 0.f, 0.f, -forwardVector.z ).GetNormalized();
		m_gameCamera.m_cameraVelocity += direction * speedFactor * deltaSeconds;
	}
}

//-----------------------------------------------------------------------------------------------
void Player::AddVertsForPlayer()
{
	// f = forward, b = back, r = right, l = left, d = down, c = center, u = up
	Vec3 backLeftDown = m_physicsBody.m_mins;
	Vec3 backRightDown = Vec3( m_physicsBody.m_mins.x, m_physicsBody.m_maxs.y, m_physicsBody.m_mins.z );
	Vec3 forwardRightDown = Vec3( m_physicsBody.m_maxs.x, m_physicsBody.m_maxs.y, m_physicsBody.m_mins.z );
	Vec3 forwardLeftDown = Vec3( m_physicsBody.m_maxs.x, m_physicsBody.m_mins.y, m_physicsBody.m_mins.z );

	Vec3 backLeftUp = Vec3( m_physicsBody.m_mins.x, m_physicsBody.m_mins.y, m_physicsBody.m_maxs.z );
	Vec3 backRightUp = Vec3( m_physicsBody.m_mins.x, m_physicsBody.m_maxs.y, m_physicsBody.m_maxs.z );
	Vec3 forwardRightUp = m_physicsBody.m_maxs;
	Vec3 forwardLeftUp = Vec3( m_physicsBody.m_maxs.x, m_physicsBody.m_mins.y, m_physicsBody.m_maxs.z );

	// Bottom
	AddVertsForCylinder3D( m_vertices, backLeftDown, backRightDown, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, backRightDown, forwardRightDown, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, forwardRightDown, forwardLeftDown, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, forwardLeftDown, backLeftDown, 0.01f, 4, m_color );

	// Top
	AddVertsForCylinder3D( m_vertices, backLeftUp, backRightUp, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, backRightUp, forwardRightUp, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, forwardRightUp, forwardLeftUp, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, forwardLeftUp, backLeftUp, 0.01f, 4, m_color );

	// Sides
	AddVertsForCylinder3D( m_vertices, backLeftDown, backLeftUp, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, backRightDown, backRightUp, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, forwardRightDown, forwardRightUp, 0.01f, 4, m_color );
	AddVertsForCylinder3D( m_vertices, forwardLeftDown, forwardLeftUp, 0.01f, 4, m_color );
}

//-----------------------------------------------------------------------------------------------
void Player::UpdateDebug()
{
	// Debug Basis
	m_debugBasisVerts.clear();

	if( m_drawRaycast )
	{
		Vec3 forwardVector = m_gameCamera.m_worldCamera->GetCameraToWorldTransform().GetIBasis3D().GetNormalized();
		Vec3 basisPos = m_gameCamera.m_cameraPosition + ( forwardVector * 50.f );

		Vec3 xArrowMid = Vec3( basisPos.x + 0.9f, basisPos.y, basisPos.z );
		Vec3 xArrowEnd = Vec3( basisPos.x + 1.25f, basisPos.y, basisPos.z );
		Vec3 yArrowMid = Vec3( basisPos.x, basisPos.y + 0.9f, basisPos.z );
		Vec3 yArrowEnd = Vec3( basisPos.x, basisPos.y + 1.25f, basisPos.z );
		Vec3 zArrowMid = Vec3( basisPos.x, basisPos.y, basisPos.z + 0.9f );
		Vec3 zArrowEnd = Vec3( basisPos.x, basisPos.y, basisPos.z + 1.25f );

		AddVertsForArrow3D( m_debugBasisVerts, basisPos, xArrowMid, xArrowEnd, 0.25f, 32, Rgba8::RED, Rgba8::RED );
		AddVertsForArrow3D( m_debugBasisVerts, basisPos, yArrowMid, yArrowEnd, 0.25f, 32, Rgba8::GREEN, Rgba8::GREEN );
		AddVertsForArrow3D( m_debugBasisVerts, basisPos, zArrowMid, zArrowEnd, 0.25f, 32, Rgba8::BLUE, Rgba8::BLUE );
	}
}

//-----------------------------------------------------------------------------------------------
std::string Player::GetPhysicsModeAsString()
{
	switch( m_physicsMode )
	{
		case PhysicsMode::WALKING:
			return "Walking";

		case PhysicsMode::FLYING:
			return "Flying";

		case PhysicsMode::NO_CLIP:
			return "No Clip";
	}

	return "";
}
