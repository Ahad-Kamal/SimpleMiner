#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"


//-----------------------------------------------------------------------------------------------
World::World()
{
	m_chunkTexture = &g_terrainSpriteSheet->GetTexture();

	Chunk* chunk1 = new Chunk( IntVec2(), this );
	m_chunks.push_back( chunk1 );

	Chunk* chunk2 = new Chunk( IntVec2( 2, -1 ), this );
	m_chunks.push_back( chunk2 );

	Chunk* chunk3 = new Chunk( IntVec2( 2, 0 ), this );
	m_chunks.push_back( chunk3 );

	Chunk* chunk4 = new Chunk( IntVec2( 2, 1 ), this );
	m_chunks.push_back( chunk4 );

	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		IntVec2 chunkCoord = m_chunks[ chunkIndex ]->m_chunkCoord;

		float globalCoordX = static_cast<float>( chunkCoord.x * 16 );
		float globalCoordY = static_cast<float>( chunkCoord.y * 16 );

		Vec3 bbLeft = Vec3( globalCoordX, globalCoordY, 0.f );
		Vec3 bbRight = Vec3( globalCoordX + 16.f, globalCoordY, 0.f );
		Vec3 btRight = Vec3( globalCoordX + 16.f, globalCoordY + 16.f, 0.f );
		Vec3 btLeft = Vec3( globalCoordX, globalCoordY + 16.f, 0.f );

		Vec3 tbLeft = Vec3( globalCoordX, globalCoordY, 128.f );
		Vec3 tbRight = Vec3( globalCoordX + 16.f, globalCoordY, 128.f );
		Vec3 ttRight = Vec3( globalCoordX + 16.f, globalCoordY + 16.f, 128.f );
		Vec3 ttLeft = Vec3( globalCoordX, globalCoordY + 16.f, 128.f );

		// Debug Chunk Bottom
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbLeft, bbRight, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbRight, btRight, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btRight, btLeft, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btLeft, bbLeft, 0.05f, 4 );

		// Debug Chunk Top
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, tbLeft, tbRight, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, tbRight, ttRight, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, ttRight, ttLeft, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, ttLeft, tbLeft, 0.05f, 4 );

		// Debug Chunk Sides
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbLeft, tbLeft, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, bbRight, tbRight, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btRight, ttRight, 0.05f, 4 );
		AddVertsForCylinder3D( m_debugVertices, m_debugIndices, btLeft, ttLeft, 0.05f, 4 );
	}

	m_debugVBO = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( 1 ), sizeof( Vertex ) );
	m_debugIBO = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( 1 ) );

	unsigned int numVertices = static_cast<unsigned int>( m_debugVertices.size() );
	unsigned int numIndices = static_cast<unsigned int>( m_debugIndices.size() );
	g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), numVertices * sizeof( Vertex ), m_debugVBO );
	g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), numIndices * sizeof( unsigned int ), m_debugIBO );

	m_player = new Player( Vec3( -50.f, -50.f, 150.f ), EulerAngles( 45.f, 45.f, 0.f ) );
	g_game->m_worldCamera->SetPosition( m_player->m_position );
	g_game->m_worldCamera->SetOrientation( m_player->m_orientation );
}

//-----------------------------------------------------------------------------------------------
World::~World()
{
	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		delete m_chunks[ chunkIndex ];
		m_chunks[ chunkIndex ] = nullptr;
	}

	delete m_debugVBO;
	m_debugVBO = nullptr;

	delete m_debugIBO;
	m_debugIBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void World::Update( float deltaSeconds )
{
	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		m_chunks[ chunkIndex ]->Update();
	}

	m_player->Update( deltaSeconds );
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		m_chunks[ chunkIndex ]->Render();

		if( g_game->m_debugDraw )
		{
			g_engine->m_render->RenderSetup();
			g_engine->m_render->DrawVertexArrayNoCopy( static_cast<unsigned int>( m_debugIndices.size() ), m_debugVBO, m_debugIBO );
		}
	}

	m_player->Render();
}

//-----------------------------------------------------------------------------------------------
unsigned int World::CalculateTotalChunkVertices()
{
	unsigned int totalVerts = 0;

	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		totalVerts += static_cast<unsigned int>( m_chunks[ chunkIndex ]->m_vertices.size() );
	}

	return totalVerts;
}

//-----------------------------------------------------------------------------------------------
unsigned int World::CalculateTotalChunkIndices()
{
	unsigned int totalIndices = 0;

	for( unsigned int chunkIndex = 0; chunkIndex < m_chunks.size(); chunkIndex++ )
	{
		totalIndices += static_cast<unsigned int>( m_chunks[ chunkIndex ]->m_indices.size() );
	}

	return totalIndices;
}
