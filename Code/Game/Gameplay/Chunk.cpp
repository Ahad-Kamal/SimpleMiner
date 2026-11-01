#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Chunk.hpp"
#include "Game/Gameplay/World.hpp"
#include "Game/Gameplay/Definitions/BlockDefinition.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Game/Framework/BlockIterator.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Curve1D.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "ThirdParty/SquirrelNoise/Noise/RawNoise.hpp"
#include "ThirdParty/SquirrelNoise/Noise/SmoothNoise.hpp"


//-----------------------------------------------------------------------------------------------
Chunk::Chunk( IntVec2 const& chunkCoord, World* owner, bool canRender /*= true*/ )
	: m_coords( chunkCoord )
	, m_owner( owner )
	, m_canRender( canRender )
{
	// Reserve space for vector
	// 16x16x128
	m_blocks.reserve( BLOCKS_PER_CHUNK );

	// Create empty blocks
	for( int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; blockIndex++ )
	{
		Block newBlock = Block( BlockType::AIR );
		m_blocks.push_back( newBlock );
	}

	GetNeighbors();

	// Create Buffers
	m_vertices.reserve( CHUNK_VERTEX_RESERVE_SIZE );
	m_indices.reserve( CHUNK_INDEX_RESERVE_SIZE );
	m_vbo = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( CHUNK_VERTEX_RESERVE_SIZE ), sizeof( Vertex ) );
	m_ibo = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( CHUNK_INDEX_RESERVE_SIZE ) );

	IntVec2 globalCoord = ChunkCoordsToGlobalCoords( m_coords );
	Vec3 globalPos = Vec3( static_cast<float>( globalCoord.x ), static_cast<float>( globalCoord.y ), 0.f ); 
	m_bounds = AABB3( globalPos, Vec3( globalPos.x + CHUNK_SIZE_X, globalPos.y + CHUNK_SIZE_Y, globalPos.z + CHUNK_SIZE_Z ) );

	// Create Debug
	m_debugVertices.reserve( DEBUG_VERTEX_RESERVE_SIZE );
	m_debugIndices.reserve( DEBUG_INDEX_RESERVE_SIZE );
	m_debugVBO = g_engine->m_render->CreateVertexBuffer( static_cast<unsigned int>( DEBUG_VERTEX_RESERVE_SIZE ), sizeof( Vertex ) );
	m_debugIBO = g_engine->m_render->CreateIndexBuffer( static_cast<unsigned int>( DEBUG_INDEX_RESERVE_SIZE ) );
}

//-----------------------------------------------------------------------------------------------
Chunk::~Chunk()
{
	//if( m_needsSaving )
	//{
	//	SaveChunk();
	//}

	delete m_vbo;
	m_vbo = nullptr;

	delete m_ibo;
	m_ibo = nullptr;

	delete m_debugVBO;
	m_debugVBO = nullptr;

	delete m_debugIBO;
	m_ibo = nullptr;

	m_blocks.clear();
}

//-----------------------------------------------------------------------------------------------
void Chunk::Update()
{

}

//-----------------------------------------------------------------------------------------------
void Chunk::Render() const
{
	if( m_canRender )
	{
		g_engine->m_render->RenderSetup( m_owner->m_chunkTexture );
		g_engine->m_render->DrawVertexArrayNoCopy( static_cast<unsigned int>( m_indices.size() ), m_vbo, m_ibo );
	}
	if( g_game->m_debugDraw )
	{
		g_engine->m_render->RenderSetup();
		g_engine->m_render->DrawVertexArrayNoCopy( static_cast<unsigned int>( m_debugIndices.size() ), m_debugVBO, m_debugIBO );
	}

	// Uncomment this if you want the game to run like shit lol
	//g_engine->m_render->DrawVertexArray( m_vertices, m_indices, m_vbo, m_ibo );
}

//-----------------------------------------------------------------------------------------------
void Chunk::GetNeighbors()
{
	ChunkMap* chunkMap = &m_owner->m_activeChunks;

	IntVec2 northCoord = IntVec2( m_coords.x, m_coords.y + 1 );
	if( chunkMap->find( northCoord ) != chunkMap->end() )
	{
		m_northNeighbor = m_owner->m_activeChunks[ northCoord ];
		m_northNeighbor->m_southNeighbor = this;
	}

	IntVec2 eastCoord = IntVec2( m_coords.x + 1, m_coords.y );
	if( chunkMap->find( eastCoord ) != chunkMap->end() )
	{
		m_eastNeighbor = m_owner->m_activeChunks[ eastCoord ];
		m_eastNeighbor->m_westNeighbor = this;
	}

	IntVec2 southCoord = IntVec2( m_coords.x, m_coords.y - 1 );
	if( chunkMap->find( southCoord ) != chunkMap->end() )
	{
		m_southNeighbor = m_owner->m_activeChunks[ southCoord ];
		m_southNeighbor->m_northNeighbor = this;
	}	

	IntVec2 westCoord = IntVec2( m_coords.x - 1, m_coords.y );
	if( chunkMap->find( westCoord ) != chunkMap->end() )
	{
		m_westNeighbor = m_owner->m_activeChunks[ westCoord ];
		m_westNeighbor->m_eastNeighbor = this;
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBlocks()
{
	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
			{
				int indexXYZ = LocalCoordsToIndex( indexX, indexY, indexZ );
				IntVec3 globalCoords = GetGlobalCoords( m_coords, indexXYZ );
				IntVec3 localCoords = GlobalCoordsToLocalCoords( globalCoords );

				CreateBlock( globalCoords, indexXYZ );
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBlock( IntVec3 const& globalCoord, int index  )
{
	float xCoord = static_cast<float>( globalCoord.x );
	float yCoord = static_cast<float>( globalCoord.y );
	float zCoord = static_cast<float>( globalCoord.z );

	Block& block = m_blocks[ index ];
	BlockDefinition blockDef = BlockDefinition::s_blockDefs[ static_cast<int>( block.m_type ) ];
	block.SetFlagsBasedOnType();

	if( block.GetIsVisible() )
	{
		AddVertsForBlock( blockDef, Vec3( xCoord, yCoord, zCoord ), index );
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::RemoveBlock( IntVec3 const& globalCoord )
{
	IntVec3 localCoord = GlobalCoordsToLocalCoords( globalCoord );
	int blockIndex = LocalCoordsToIndex( localCoord );
	m_blocks[ blockIndex ].m_type = BlockType::AIR;
	m_isDirty = true;
}

//-----------------------------------------------------------------------------------------------
void Chunk::RemoveBlock( int blockIndex )
{
	m_blocks[ blockIndex ].m_type = BlockType::AIR;
	m_isDirty = true;
	m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddBlock( int blockIndex, BlockType type )
{
	m_blocks[ blockIndex ].m_type = type;
	m_isDirty = true;
	m_needsSaving = true;
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddVertsForBlock( BlockDefinition const& blockType, Vec3 const& coord, int index )
{
	AABB3 bounds = AABB3( coord, Vec3( coord.x + 1.f, coord.y + 1.f, coord.z + 1.f ) );
	AABB2 topUVs = blockType.GetTopUVs();
	AABB2 sideUVs = blockType.GetSideUVs();
	AABB2 bottomUVs = blockType.GetBottomUVs();

	BlockIterator currBlockIter = BlockIterator( this, index );

	// Get Neighbors
	BlockIterator eastNeighbor = currBlockIter.GetEastNeighbor();
	BlockIterator westNeighbor = currBlockIter.GetWestNeighbor();
	BlockIterator northNeighbor = currBlockIter.GetNorthNeighbor();
	BlockIterator southNeighbor = currBlockIter.GetSouthNeighbor();
	BlockIterator aboveNeighbor = currBlockIter.GetAboveNeighbor();
	BlockIterator belowNeighbor = currBlockIter.GetBelowNeighbor();

	// Check which faces need to be rendered based on if the block has a neighbor or if the neighbor isn't visible.
	// Encode outdoor and indoor light values into the red and green channels respectively. The blue channel represents the overall lighting value
	// +X Face
	if( !eastNeighbor.IsValid() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ),
			bounds.m_maxs, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( 0, 0, 230 ), sideUVs );
	}
	else if( !BlockDefinition::GetBlockDefFromType( eastNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		Block* eastBlock = eastNeighbor.GetBlock();
		unsigned int ourdoorLightValue = static_cast<unsigned int>( RangeMapClamped( eastBlock->GetOutdoorLighting(), 0, 15, 0.f, 255.f ) );
		unsigned int indoorLightValue = static_cast<unsigned int>( RangeMapClamped( eastBlock->GetIndoorLighting(), 0, 15, 0.f, 255.f ) );

		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), 
		bounds.m_maxs, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( ourdoorLightValue, indoorLightValue, 230 ), sideUVs );
	}
	// -X Face
	if( !westNeighbor.IsValid() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), bounds.m_mins,
			Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Rgba8( 0, 0, 230 ), sideUVs );
	}
	else if( !BlockDefinition::GetBlockDefFromType( westNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		Block* westBlock = westNeighbor.GetBlock();
		unsigned int ourdoorLightValue = static_cast<unsigned int>( RangeMapClamped( westBlock->GetOutdoorLighting(), 0, 15, 0.f, 255.f ) );
		unsigned int indoorLightValue = static_cast<unsigned int>( RangeMapClamped( westBlock->GetIndoorLighting(), 0, 15, 0.f, 255.f ) );

		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), bounds.m_mins, 
		Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Rgba8( ourdoorLightValue, indoorLightValue, 230 ), sideUVs );
	}
	// +Y Face
	if( !northNeighbor.IsValid() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ),
			Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8( 0, 0, 200 ), sideUVs );
	}
	else if( !BlockDefinition::GetBlockDefFromType( northNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		Block* northBlock = northNeighbor.GetBlock();
		unsigned int ourdoorLightValue = static_cast<unsigned int>( RangeMapClamped( northBlock->GetOutdoorLighting(), 0, 15, 0.f, 255.f ) );
		unsigned int indoorLightValue = static_cast<unsigned int>( RangeMapClamped( northBlock->GetIndoorLighting(), 0, 15, 0.f, 255.f ) );

		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), 
		Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8( ourdoorLightValue, indoorLightValue, 200 ), sideUVs );
	}
	// -Y Face
	if( !southNeighbor.IsValid() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, bounds.m_mins, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ),
			Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( 0, 0, 200 ), sideUVs );
	}
	else if( !BlockDefinition::GetBlockDefFromType( southNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		Block* southBlock = southNeighbor.GetBlock();
		unsigned int ourdoorLightValue = static_cast<unsigned int>( RangeMapClamped( southBlock->GetOutdoorLighting(), 0, 15, 0.f, 255.f ) );
		unsigned int indoorLightValue = static_cast<unsigned int>( RangeMapClamped( southBlock->GetIndoorLighting(), 0, 15, 0.f, 255.f ) );

		AddVertsForQuad3D( m_vertices, m_indices, bounds.m_mins, Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), 
		Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), Rgba8( ourdoorLightValue, indoorLightValue, 200 ), sideUVs );
	}
	// +Z Face
	if( !aboveNeighbor.IsValid() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ),
			Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8( 0, 0, 255 ), topUVs );
	}
	else if( !BlockDefinition::GetBlockDefFromType( aboveNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		Block* aboveBlock = aboveNeighbor.GetBlock();
		unsigned int ourdoorLightValue = static_cast<unsigned int>( RangeMapClamped( aboveBlock->GetOutdoorLighting(), 0, 15, 0.f, 255.f ) );
		unsigned int indoorLightValue = static_cast<unsigned int>( RangeMapClamped( aboveBlock->GetIndoorLighting(), 0, 15, 0.f, 255.f ) );

		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z ), Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z ), 
		Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z ), bounds.m_maxs, Rgba8( ourdoorLightValue, indoorLightValue, 255 ), topUVs);
	}
	// -Z Face
	if( !belowNeighbor.IsValid() )
	{
		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ),
			bounds.m_mins, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), Rgba8( 0, 0, 255 ), bottomUVs );
	}
	else if( !BlockDefinition::GetBlockDefFromType( belowNeighbor.GetBlock()->m_type ).IsVisible() )
	{
		Block* belowBlock = belowNeighbor.GetBlock();
		unsigned int ourdoorLightValue = static_cast<unsigned int>( RangeMapClamped( belowBlock->GetOutdoorLighting(), 0, 15, 0.f, 255.f ) );
		unsigned int indoorLightValue = static_cast<unsigned int>( RangeMapClamped( belowBlock->GetIndoorLighting(), 0, 15, 0.f, 255.f ) );

		AddVertsForQuad3D( m_vertices, m_indices, Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z ), Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z ), 
		bounds.m_mins, Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z ), Rgba8( ourdoorLightValue, indoorLightValue, 255 ), bottomUVs );
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::SaveChunk()
{
	std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", m_coords.x, m_coords.y );
	ChunkHeader header = ChunkHeader();
	ChunkRun run = ChunkRun();
	
	BlockType currentBlockRun = m_blocks[ 0 ].m_type;
	int currentRun = 1;

	for( unsigned int blockIndex = 1; blockIndex < m_blocks.size(); blockIndex++ )
	{
		BlockType currentBlockType = m_blocks[ blockIndex ].m_type;
		if( currentBlockRun == currentBlockType )
		{
			currentRun++;
			if( currentRun == ChunkRun::RUN_LENGTH )
			{
				run.m_buffer.push_back( static_cast<uint8_t>( currentBlockRun ) );
				run.m_buffer.push_back( static_cast<uint8_t>( currentRun ) );
				currentRun = 0;
			}
		}
		else
		{
			run.m_buffer.push_back( static_cast<uint8_t>( currentBlockRun ) );
			run.m_buffer.push_back( static_cast<uint8_t>( currentRun ) );
			currentBlockRun = currentBlockType;
			currentRun = 1;
		}
	}

	if( currentRun != 0 )
	{
		run.m_buffer.push_back( static_cast<uint8_t>( currentBlockRun ) );
		run.m_buffer.push_back( static_cast<uint8_t>( currentRun ) );
	}

	std::vector<uint8_t> finalBuffer = header.m_buffer;
	finalBuffer.reserve( 8 + BLOCKS_PER_CHUNK );
	finalBuffer.insert( finalBuffer.end(), run.m_buffer.begin(), run.m_buffer.end() );
	FileWriteFromBuffer( finalBuffer, fileName );
}

//-----------------------------------------------------------------------------------------------
void Chunk::LoadChunk()
{
	std::vector<uint8_t> inBuffer;
	std::string fileName = Stringf( "Saves/Chunk(%i,%i).chunk", m_coords.x, m_coords.y );
	FileReadToBuffer( inBuffer, fileName );
	uint8_t* dataPointer = &inBuffer[ 0 ];
	uint8_t* endPointer = &inBuffer[ inBuffer.size() - 1 ];
	endPointer++;

	// Check if file is valid
	if( *dataPointer != 'G' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	if( *++dataPointer != 'C' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	if( *++dataPointer != 'H' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	if( *++dataPointer != 'K' )
	{
		ERROR_AND_DIE( fileName + " is not a valid chunk file" );
	}
	dataPointer += 5;

	// Set types
	int blockIndex = 0;
	while( dataPointer != endPointer )
	{
		BlockType currentBlockRun = static_cast<BlockType>( *dataPointer++ );
		int currentRun = static_cast<int>( *dataPointer++ );
		for( int i = blockIndex; i < currentRun + blockIndex; i++ )
		{
			m_blocks[ i ].m_type = currentBlockRun;
		}
		blockIndex += currentRun;
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::GenerateBlocks()
{
	float continentHeightOffsetMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	PiecewiseCurve1D continentHeightCurve = CreateContinentalHeightCurve();
	float continentSquashMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	PiecewiseCurve1D continentSquashCurve = CreateContinentalSquashCurve();

	float erosionHeightOffsetMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	PiecewiseCurve1D erosionHeightCurve = CreateErosionHeightCurve();
	float erosionSquashMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	PiecewiseCurve1D erosionSquashCurve = CreateErosionSquashCurve();

	float pvHeightOffsetMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	PiecewiseCurve1D pvHeightCurve = CreatePeaksAndValleysHeightCurve();
	float pvSquashMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	PiecewiseCurve1D pvSquashCurve = CreatePeaksAndValleysSquashCurve();

	int dirtDepthMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	float humidityMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	float temperatureMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];

	// Noise pass
	for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	{
		for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
		{
			IntVec2 localCoords = IntVec2( indexX, indexY );
			IntVec2 globalCoords = GetGlobalCoords( m_coords, localCoords );
			int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;

			// Continentalness
			float continentNoiseValue = Compute2dPerlinNoise( static_cast<float>( globalCoords.x + 0.5f ), static_cast<float>( globalCoords.y + 0.5f ), 
										CONTINENT_NOISE_SCALE, CONTINENT_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, GAME_SEED );

			continentHeightOffsetMap[ indexXY ] = continentHeightCurve.Evaluate( continentNoiseValue );
			continentSquashMap[ indexXY ] = continentSquashCurve.Evaluate( continentNoiseValue );

			float erosionNoiseValue = Compute2dPerlinNoise( static_cast<float>( globalCoords.x + 0.5f ), static_cast<float>( globalCoords.y + 0.5f ),
										EROSION_NOISE_SCALE, EROSION_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, GAME_SEED );

			// Erosion
			erosionHeightOffsetMap[ indexXY ] = erosionHeightCurve.Evaluate( erosionNoiseValue );
			erosionSquashMap[ indexXY ] = erosionSquashCurve.Evaluate( erosionNoiseValue );

			// Peaks and Valleys
			float pvNoiseValue = Compute2dPerlinNoise( static_cast<float>( globalCoords.x + 0.5f ), static_cast<float>( globalCoords.y + 0.5f ),
									PEAKS_AND_VALLEYS_NOISE_SCALE, PEAKS_AND_VALLEYS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, GAME_SEED );
			pvNoiseValue = 1.f - fabsf( 3.f * fabsf( pvNoiseValue ) - 2.f );

			pvHeightOffsetMap[ indexXY ] = pvHeightCurve.Evaluate( pvNoiseValue );
			pvSquashMap[ indexXY ] = pvSquashCurve.Evaluate( pvNoiseValue );

			// Subsurface
			float dirtDepthPct = Get2dNoiseZeroToOne( globalCoords.x, globalCoords.y, GAME_SEED );
			float dirtDepth = MIN_DIRT_OFFSET_Z + std::round( dirtDepthPct * ( MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z ) );
			dirtDepthMap[ indexXY ] = static_cast<int>( dirtDepth );
			
			// Temperature
			float temperature = Compute2dPerlinNoise( static_cast<float>( globalCoords.x ), static_cast<float>( globalCoords.y ),
									TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,	DEFAULT_NOISE_OCTAVE_SCALE, true, GAME_SEED + 1 );
			temperatureMap[ indexXY ] = temperature;

			// Humidity
			float humidity = Compute2dPerlinNoise( static_cast<float>( globalCoords.x ), static_cast<float>( globalCoords.y ),
									HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, GAME_SEED + 2 );
			humidityMap[ indexXY ] = humidity;
		}
	}

	// Terrain pass
	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
			{
				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
				Vec3 globalCoords = Vec3( GetGlobalCoords( m_coords, localCoords ) );

				int index = LocalCoordsToIndex( localCoords );
				BlockType type = BlockType::AIR;
				Block& currentBlock = m_blocks[ index ];
				int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;

				// Continentalness
				float continentHeightOffset = continentHeightOffsetMap[ indexXY ];
				float continentSquash = continentSquashMap[ indexXY ];

				float continentalTerrainHeight = CONTINENT_DEFAULT_TERRAIN_HEIGHT + ( continentHeightOffset * ( CHUNK_SIZE_Z * 0.5f ) );
				float coninentalTerrainOffset = ( globalCoords.z - continentalTerrainHeight ) / CONTINENT_DEFAULT_TERRAIN_HEIGHT;
				float densityValue = Compute3dPerlinNoise( globalCoords.x + 0.5f, globalCoords.y + 0.5f, globalCoords.z + 0.5f, 
										DENSITY_NOISE_SCALE, DENSITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, GAME_SEED ) 
										+ ( DENSITY_BIAS * ( globalCoords.z - CONTINENT_DEFAULT_TERRAIN_HEIGHT ) );

				// Erosion
				float erosionHeightOffset = erosionHeightOffsetMap[ indexXY ];
				float erosionSquash = erosionSquashMap[ indexXY ];

				float erosionTerrainHeight = EROSION_DEFAULT_TERRAIN_HEIGHT + ( erosionHeightOffset * ( CHUNK_SIZE_Z * 0.5f ) );
				float erosionTerrainOffset = ( globalCoords.z - erosionTerrainHeight ) / EROSION_DEFAULT_TERRAIN_HEIGHT;

				// Peaks and Valleys
				float pvHeightOffset = pvHeightOffsetMap[ indexXY ];
				float pvSquash = pvSquashMap[ indexXY ];

				float pvTerrainHeight = PEAKS_AND_VALLEYS_DEFAULT_TERRAIN_HEIGHT + ( pvHeightOffset * ( CHUNK_SIZE_Z * 0.5f ) );
				float pvTerrainOffset = ( globalCoords.z - pvTerrainHeight ) / PEAKS_AND_VALLEYS_DEFAULT_TERRAIN_HEIGHT;

				// Final Density
				densityValue += continentHeightOffset + erosionHeightOffset + pvHeightOffset;
				densityValue -= ( continentSquash * coninentalTerrainOffset ) + ( erosionSquash * erosionTerrainOffset ) + ( pvSquash * pvTerrainOffset );
				densityValue = RangeMap( densityValue, -1.f, 1.f, 1.f, -1.f );

				if( densityValue > 0.f )
				{
					type = BlockType::STONE;
				}
				else if( globalCoords.z <= SEA_LEVEL )
				{
					type = BlockType::WATER;
				}

				currentBlock.m_type = type;
			}
		}
	}

	// Biome pass
	BiomeType biomeMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
			{
				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
				Vec3 globalCoords = Vec3( GetGlobalCoords( m_coords, localCoords ) );

				int index = LocalCoordsToIndex( localCoords );
				Block& currentBlock = m_blocks[ index ];
				BlockIterator currBlockIter = BlockIterator( this, index );
				BlockType type = currentBlock.m_type;
				int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
				bool isSurface = false;
				BiomeType biome = BiomeType::INVALID;

				if( type != BlockType::AIR )
				{
					BlockIterator northNeighbor = currBlockIter.GetAboveNeighbor();
					int northIndex = northNeighbor.m_blockIndex;
					if( northIndex != -1 && m_blocks[ northIndex ].m_type == BlockType::AIR )
					{
						isSurface = true;
					}
				}

				// Surface Replacement
				bool isDirt = true;

				if( isSurface )
				{
					//---------------------------------------
					float continentalness = RangeMap( continentHeightOffsetMap[ indexXY ], -1.f, 1.f, 1.f, -1.f );
					float erosion = RangeMap( erosionHeightOffsetMap[ indexXY ], -1.f, 1.f, 1.f, -1.f );
					float peaksValleys = RangeMap( pvHeightOffsetMap[ indexXY ], -1.f, 1.f, 1.f, -1.f );
					float temperature = temperatureMap[ indexXY ];
					float humdity = humidityMap[ indexXY ];

					biome = GetBiomeType( continentalness, erosion, peaksValleys, temperature, humdity );
					biomeMap[ indexXY ] = biome;

					isDirt = ReplaceBlockType( currentBlock, biome, indexZ, temperature, index );
					type = currentBlock.m_type;
				}

				// Subsurface Replacement
				// Dirt
				if( isSurface && isDirt && type != BlockType::WATER && type != BlockType::ICE )
				{
					BlockIterator blockIter = currBlockIter;
					int dirtDepth = dirtDepthMap[ indexXY ];

					if( biome == BiomeType::DESERT )
					{
						for( int i = 0; i < dirtDepth; i++ )
						{
							BlockIterator southNeighbor = blockIter.GetBelowNeighbor();
							int southIndex = southNeighbor.m_blockIndex;
							if( southIndex != -1 && m_blocks[ southIndex ].m_type != BlockType::AIR )
							{
								if( m_blocks[ southIndex ].m_type == BlockType::WATER )
								{
									break;
								}

								m_blocks[ southIndex ].m_type = BlockType::SAND;
							}
							blockIter = southNeighbor;
						}
					}
					
					for( int i = 0; i < dirtDepth; i++ )
					{
						BlockIterator southNeighbor = blockIter.GetBelowNeighbor();
						int southIndex = southNeighbor.m_blockIndex;
						if( southIndex != -1 && m_blocks[ southIndex ].m_type != BlockType::AIR )
						{
							m_blocks[ southIndex ].m_type = BlockType::DIRT;
						}
						blockIter = southNeighbor;
					}
				}
				// Ore
				else if( !isSurface )
				{
					if( globalCoords.z == OBSIDIAN_Z )
					{
						type = BlockType::OBSIDIAN;
					}
					else if( globalCoords.z == LAVA_Z )
					{
						type = BlockType::LAVA;
					}
					else if( type == BlockType::STONE && globalCoords.z < SEA_LEVEL )
					{
						float oreNoise = Get3dNoiseZeroToOne( static_cast<int>( globalCoords.x ), static_cast<int>( globalCoords.y ), static_cast<int>( globalCoords.z ) );
						if( oreNoise < DIAMOND_CHANCE )
						{
							type = BlockType::DIAMOND;
						}
						else if( oreNoise < GOLD_CHANCE )
						{
							type = BlockType::GOLD;
						}
						else if( oreNoise < IRON_CHANCE )
						{
							type = BlockType::IRON;
						}
						else if( oreNoise < COAL_CHANCE )
						{
							type = BlockType::COAL;
						}
						else
						{
							type = BlockType::STONE;
						}
					}

					currentBlock.m_type = type;
					continue;
				}
			}
		}
	}

	// Tree pass
	for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	{
		for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
		{
			IntVec2 localCoords = IntVec2( indexX, indexY );
			Vec2 globalCoords = Vec2( GetGlobalCoords( m_coords, localCoords ) );
			int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
			BiomeType biome = biomeMap[ indexXY ];

			BlockIterator blockIter = BlockIterator( this, indexXY );
			BlockType type = m_blocks[ blockIter.m_blockIndex ].m_type;
			while( type != BlockType::AIR )
			{
				blockIter = blockIter.GetAboveNeighbor();

				if( blockIter.m_blockIndex <= -1 )
				{
					break;
				}
				type = m_blocks[ blockIter.m_blockIndex ].m_type;
			}
			blockIter = blockIter.GetBelowNeighbor();
			
			if( blockIter.m_blockIndex <= -1 )
			{
				continue;
			}

			int surfaceIndex = blockIter.m_blockIndex;
			AddTreeIfAble( globalCoords, biome, surfaceIndex );
		}
	}

	// Neighbor checking pass
	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			IntVec3 eastLocalCoords = IntVec3( CHUNK_SIZE_X - 1, indexY, indexZ );
			int eastIndex = LocalCoordsToIndex( eastLocalCoords );
			BlockIterator blockIter = BlockIterator( this, eastIndex );

			BlockIterator eastBlockIter = blockIter.GetEastNeighbor();
			if( eastBlockIter.IsValid() )
			{
				Block* eastBlock = eastBlockIter.GetBlock();
				BlockIterator easterBlockIter = eastBlockIter.GetEastNeighbor();
				Block* easterBlock = easterBlockIter.GetBlock();

				// If tree is crossing a boundary, finish the tree
				if( IsLog( eastBlock->m_type ) && IsLeaf( easterBlock->m_type ) )
				{
					bool isSnowy = IsSnowy( easterBlock->m_type );
					BlockType leafType = GetLeafTypeFromLog( eastBlock->m_type, isSnowy );

					blockIter.GetBlock()->m_type = leafType;
				}

				// Mark neighbor block lighting as dirty
				if( !eastBlock->GetIsLightDirty() )
				{
					m_owner->MarkLightingDirtyIfNotOpaque( eastBlockIter );
				}
			}

			IntVec3 westLocalCoords = IntVec3( 0, indexY, indexZ );
			int westIndex = LocalCoordsToIndex( westLocalCoords );
			blockIter = BlockIterator( this, westIndex );

			BlockIterator westBlockIter = blockIter.GetWestNeighbor();
			if( westBlockIter.IsValid() )
			{
				Block* westBlock = westBlockIter.GetBlock();
				BlockIterator westerBlockIter = westBlockIter.GetWestNeighbor();
				Block* westerBlock = westerBlockIter.GetBlock();

				// If tree is crossing a boundary, finish the tree
				if( IsLog( westBlock->m_type ) && IsLeaf( westerBlock->m_type ) )
				{
					bool isSnowy = IsSnowy( westerBlock->m_type );				
					BlockType leafType = GetLeafTypeFromLog( westBlock->m_type, isSnowy );

					blockIter.GetBlock()->m_type = leafType;
				}

				// Mark neighbor block lighting as dirty
				if( !westBlock->GetIsLightDirty() )
				{
					m_owner->MarkLightingDirtyIfNotOpaque( westBlockIter );
				}
			}
		}

		for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
		{
			IntVec3 northLocalCoords = IntVec3( indexX, CHUNK_SIZE_Y - 1, indexZ );
			int northIndex = LocalCoordsToIndex( northLocalCoords );
			BlockIterator blockIter = BlockIterator( this, northIndex );

			BlockIterator northBlockIter = blockIter.GetNorthNeighbor();
			if( northBlockIter.IsValid() )
			{
				Block* northBlock = northBlockIter.GetBlock();
				BlockIterator northerBlockIter = northBlockIter.GetNorthNeighbor();
				Block* northerBlock = northerBlockIter.GetBlock();

				// If tree is crossing a boundary, finish the tree
				if( IsLog( northBlock->m_type ) && IsLeaf( northerBlock->m_type ))
				{
					bool isSnowy = IsSnowy( northerBlock->m_type );
					BlockType leafType = GetLeafTypeFromLog( northBlock->m_type, isSnowy );

					blockIter.GetBlock()->m_type = leafType;
				}

				// Mark neighbor block lighting as dirty
				if( !northBlock->GetIsLightDirty() )
				{
					m_owner->MarkLightingDirtyIfNotOpaque( northBlockIter );
				}
			}

			IntVec3 southLocalCoords = IntVec3( indexX, 0, indexZ );
			int southIndex = LocalCoordsToIndex( southLocalCoords );
			blockIter = BlockIterator( this, southIndex );

			BlockIterator southBlockIter = blockIter.GetSouthNeighbor();
			if( southBlockIter.IsValid() )
			{
				Block* southBlock = southBlockIter.GetBlock();
				BlockIterator southerBlockIter = southBlockIter.GetSouthNeighbor();
				Block* southerBlock = southBlockIter.GetBlock();

				// If tree is crossing a boundary, finish the tree
				if( IsLog( southBlock->m_type ) && IsLeaf( southerBlock->m_type ) )
				{
					bool isSnowy = IsSnowy( southerBlock->m_type );
					BlockType leafType = GetLeafTypeFromLog( southBlock->m_type, isSnowy );

					blockIter.GetBlock()->m_type = leafType;
				}

				// Mark neighbor block lighting as dirty
				if( !southBlock->GetIsLightDirty() )
				{
					m_owner->MarkLightingDirtyIfNotOpaque( southBlockIter );
				}
			}
		}
	}

	//

	// Tell neighbors to regenerate
	if( m_northNeighbor ) { m_northNeighbor->m_isDirty = true; }
	if( m_eastNeighbor ) { m_eastNeighbor->m_isDirty = true; }
	if( m_southNeighbor ) { m_southNeighbor->m_isDirty = true; }
	if( m_westNeighbor ) { m_westNeighbor->m_isDirty = true; }
}

// Old generation
//{
//	/*
	//	// Derive deterministic seeds for each noise channel
	//	unsigned int terrainSeed = GAME_SEED;
	//	unsigned int humiditySeed = GAME_SEED + 1;
	//	unsigned int temperatureSeed = GAME_SEED + 2;
	//	unsigned int hillSeed = GAME_SEED + 3;
	//	unsigned int oceanSeed = GAME_SEED + 4;
	//	unsigned int dirtSeed = GAME_SEED + 5;

	//	// Allocate per-(x,y) maps
	//	int heightMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	//	int dirtDepthMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	//	float humidityMapXY[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];
	//	float temperatureMap[ CHUNK_SIZE_X * CHUNK_SIZE_Y ];

	//	// Pass 1: compute surface & biome fields per (x,y) pillar
	//	for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	//	{
	//		for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
	//		{
	//			int globalX = ( m_coords.x * CHUNK_SIZE_X ) + indexX;
	//			int globalY = ( m_coords.y * CHUNK_SIZE_Y ) + indexY;

	//			float humidity = 0.5f + 0.5f * Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, humiditySeed );

	//			float temperature = Get2dNoiseNegOneToOne( globalX, globalY, temperatureSeed ) * TEMPERATURE_RAW_NOISE_SCALE;
	//			temperature += 0.5f + 0.5f * Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, temperatureSeed );

	//			float rawHill = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				HILLINESS_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, hillSeed );
	//			float hill = SmoothStep3( RangeMap( rawHill, -1.f, 1.f, 0.f, 1.f ) );

	//			float ocean = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				OCEANESS_NOISE_SCALE, OCEANESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, oceanSeed );

	//			float rawTerrain = Compute2dPerlinNoise( static_cast<float>( globalX ), static_cast<float>( globalY ),
	//				TERRAIN_NOISE_SCALE, TERRAIN_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE,
	//				DEFAULT_NOISE_OCTAVE_SCALE, true, terrainSeed );

	//			// Base terrain height with river/hill shaping
	//			float terrainHeightF = DEFAULT_TERRAIN_HEIGHT + ( hill *
	//				RangeMap( fabsf( rawTerrain ), 0.f, 1.f, -RIVER_DEPTH, DEFAULT_TERRAIN_HEIGHT ) );

	//			// Ocean depressions
	//			if( ocean > OCEAN_START_THRESHOLD )
	//			{
	//				float oceanBlend = RangeMapClamped( ocean, OCEAN_START_THRESHOLD, OCEAN_END_THRESHOLD, 0.f, 1.f );
	//				terrainHeightF -= Interpolate( 0.f, OCEAN_DEPTH, oceanBlend );
	//			}

	//			// Dirt layer thickness driven by noise
	//			float dirtDepthPct = Get2dNoiseZeroToOne( globalX, globalY, dirtSeed );
	//			float dirtDepth = MIN_DIRT_OFFSET_Z + std::round( dirtDepthPct * ( MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z ) );

	//			int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
	//			humidityMapXY[ indexXY ] = humidity;
	//			temperatureMap[ indexXY ] = temperature;
	//			heightMapXY[ indexXY ] = static_cast<int>( floorf( terrainHeightF ) );
	//			dirtDepthMapXY[ indexXY ] = static_cast<int>( dirtDepth );
	//		}
	//	}

	//	// Pass 2: assign block types for every (x,y,z)
	//	for( int indexZ = 0; indexZ < CHUNK_SIZE_Z; indexZ++ )
	//	{
	//		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
	//		{
	//			for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
	//			{
	//				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
	//				IntVec3 globalCoords = GetGlobalCoords( m_coords, localCoords );
	//				int index = LocalCoordsToIndex( localCoords );
	//				int indexXY = ( indexY * CHUNK_SIZE_X ) + indexX;
	//				BlockType type = BlockType::AIR;
	//				Block& currentBlock = m_blocks[ index ];

	//				float humidity = humidityMapXY[ indexXY ];
	//				float temperature = temperatureMap[ indexXY ];
	//				int terrainHeight = heightMapXY[ indexXY ];
	//				int dirtDepth = dirtDepthMapXY[ indexXY ];

	//				// Temperature-driven ice ceiling depth
	//				int iceDepth = static_cast<int>( DEFAULT_TERRAIN_HEIGHT - floorf( RangeMapClamped(
	//					temperature, ICE_TEMPERATURE_MAX, ICE_TEMPERATURE_MIN, ICE_DEPTH_MIN, ICE_DEPTH_MAX ) ) );

	//				// Water and ice between surface and sea level
	//				if( globalCoords.z > terrainHeight && globalCoords.z < SEA_LEVEL_Z )
	//				{
	//					type = BlockType::WATER;
	//					if( temperature < 0.38f && globalCoords.z > iceDepth )
	//					{
	//						type = BlockType::ICE;
	//					}

	//					currentBlock.m_type = type;
	//				}

	//				// Surface block (grass vs sand by humidity and elevation)
	//				if( globalCoords.z == terrainHeight )
	//				{
	//					type = BlockType::GRASS;
	//					if( humidity < MIN_SAND_HUMIDITY )
	//					{
	//						type = BlockType::SAND;
	//					}
	//					if( humidity < MAX_SAND_HUMIDITY && terrainHeight <= DEFAULT_TERRAIN_HEIGHT )
	//					{
	//						type = BlockType::SAND;
	//					}

	//					currentBlock.m_type = type;
	//				}

	//				// Subsurface: dirt or sand cap above stone/ores
	//				int dirtTopZ = terrainHeight - dirtDepth;
	//				int sandTopZ = terrainHeight - static_cast<int>( floorf( RangeMapClamped(
	//					humidity, MIN_SAND_DEPTH_HUMIDITY, MAX_SAND_HUMIDITY, SAND_DEPTH_MIN, SAND_DEPTH_MAX ) ) );

	//				if( globalCoords.z < terrainHeight && globalCoords.z >= dirtTopZ )
	//				{
	//					type = BlockType::DIRT;
	//					if( globalCoords.z > sandTopZ )
	//					{
	//						type = BlockType::SAND;
	//					}

	//					currentBlock.m_type = type;
	//				}

	//				// Deep underground: special layers, lava/obsidian, ores, stone
	//				if( globalCoords.z < dirtTopZ )
	//				{
	//					if( globalCoords.z == OBSIDIAN_Z )
	//					{
	//						type = BlockType::OBSIDIAN;
	//					}
	//					else if( globalCoords.z == LAVA_Z )
	//					{
	//						type = BlockType::LAVA;
	//					}
	//					else
	//					{
	//						float oreNoise = Get3dNoiseZeroToOne( globalCoords.x, globalCoords.y, globalCoords.z );
	//						if( oreNoise < DIAMOND_CHANCE )
	//						{
	//							type = BlockType::DIAMOND;
	//						}
	//						else if( oreNoise < GOLD_CHANCE )
	//						{
	//							type = BlockType::GOLD;
	//						}
	//						else if( oreNoise < IRON_CHANCE )
	//						{
	//							type = BlockType::IRON;
	//						}
	//						else if( oreNoise < COAL_CHANCE )
	//						{
	//							type = BlockType::COAL;
	//						}
	//						else
	//						{
	//							type = BlockType::STONE;
	//						}
	//					}

	//					currentBlock.m_type = type;
	//				}
	//			}
	//		}
	//	}
	//	*/
//}

//-----------------------------------------------------------------------------------------------
void Chunk::InitializeLighting()
{
	// IsSky pass
	for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexZ = CHUNK_SIZE_Z - 1; indexZ >= 0; indexZ-- )
			{
				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
				Vec3 globalCoords = Vec3( GetGlobalCoords( m_coords, localCoords ) );

				int index = LocalCoordsToIndex( localCoords );
				Block& currentBlock = m_blocks[ index ];
				BlockDefinition blockDef = BlockDefinition::GetBlockDefFromType( currentBlock.m_type );

				if( blockDef.IsOpaque() )
				{
					break;
				}

				currentBlock.SetIsSky( true );
			}
		}
	}

	// Light influence pass
	for( int indexX = 0; indexX < CHUNK_SIZE_X; indexX++ )
	{
		for( int indexY = 0; indexY < CHUNK_SIZE_Y; indexY++ )
		{
			for( int indexZ = CHUNK_SIZE_Z - 1; indexZ >= 0; indexZ-- )
			{
				IntVec3 localCoords = IntVec3( indexX, indexY, indexZ );
				Vec3 globalCoords = Vec3( GetGlobalCoords( m_coords, localCoords ) );

				int index = LocalCoordsToIndex( localCoords );
				Block& currentBlock = m_blocks[ index ];
				BlockDefinition blockDef = BlockDefinition::GetBlockDefFromType( currentBlock.m_type );
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddTreeIfAble( Vec2 globalCoords, BiomeType biome, int index )
{	
	BlockType type = m_blocks[ index ].m_type;
	if( type == BlockType::WATER || type == BlockType::ICE )
	{
		return;
	}

	float myNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f, globalCoords.y + 0.5f );
	std::vector<float> neighborNoise;

	for( int i = 0; i < 4; i++ )
	{
		float northNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f + i, globalCoords.y + 0.5f );
		neighborNoise.push_back( northNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float northEastNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f + i, globalCoords.y + 0.5f + i );
		neighborNoise.push_back( northEastNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float eastNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f, globalCoords.y + 0.5f + i );
		neighborNoise.push_back( eastNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float southEastNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f - i, globalCoords.y + 0.5f + i );
		neighborNoise.push_back( southEastNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float southNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f - i, globalCoords.y + 0.5f );
		neighborNoise.push_back( southNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float southWestNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f - i, globalCoords.y + 0.5f - i );
		neighborNoise.push_back( southWestNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float westNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f, globalCoords.y + 0.5f - i );
		neighborNoise.push_back( westNoise );
	}

	for( int i = 0; i < 4; i++ )
	{
		float northWestNoise = Compute2dPerlinNoise( globalCoords.x + 0.5f + i, globalCoords.y + 0.5f - i );
		neighborNoise.push_back( northWestNoise );
	}

	for( unsigned int i = 0; i < neighborNoise.size(); i++ )
	{
		if( myNoise < neighborNoise[ i ] )
		{
			return;
		}
	}	

	BlockType trunk;
	BlockType leaves;
	float randNum;
	switch( biome )
	{
		case BiomeType::DESERT:
			trunk = BlockType::CACTUS_LOG;
			leaves = BlockType::CACTUS_LOG;
			break;

		case BiomeType::SAVANNA:
			randNum = g_rng->RollRandomFloatZeroToOne();
			if( randNum > 0.5f )
			{
				trunk = BlockType::ACACIA_LOG;
				leaves = BlockType::ACACIA_LEAVES;
			}
			else
			{
				trunk = BlockType::CACTUS_LOG;
				leaves = BlockType::CACTUS_LOG;
			}
			break;

		case BiomeType::FOREST:
			 randNum = g_rng->RollRandomFloatZeroToOne();
			if( randNum > 0.5f )
			{
				trunk = BlockType::OAK_LOG;
				leaves = BlockType::OAK_LEAVES;
			}
			else
			{
				trunk = BlockType::BIRCH_LOG;
				leaves = BlockType::BIRCH_LEAVES;
			}
			break;

		case BiomeType::JUNGLE:
			trunk = BlockType::JUNGLE_LOG;
			leaves = BlockType::JUNGLE_LEAVES;
			break;

		case BiomeType::TAIGA:
			trunk = BlockType::SPRUCE_LOG;
			leaves = BlockType::SPRUCE_LEAVES;
			break;

		case BiomeType::SNOWY_TAIGA:
			trunk = BlockType::SPRUCE_LOG;
			leaves = BlockType::SPRUCE_LEAVES_SNOW;
			break;

		default:
			return;
	}

	BlockIterator blockIter = BlockIterator( this, index );

	for( int i = 0; i < 4; i++ )
	{
		blockIter = blockIter.GetAboveNeighbor();

		BlockIterator northNeighbor = blockIter.GetNorthNeighbor();
		BlockIterator eastNeighbor = blockIter.GetEastNeighbor();
		BlockIterator westNeighbor = blockIter.GetWestNeighbor();
		BlockIterator southNeighbor = blockIter.GetSouthNeighbor();
		if( i == 0 )
		{
			if( northNeighbor.m_blockIndex != -1 )
			{
				type = m_blocks[ northNeighbor.m_blockIndex ].m_type;
				if( IsTreeish( type ) )
				{
					return;
				}
			}
			if( eastNeighbor.m_blockIndex != -1 )
			{
				type = m_blocks[ eastNeighbor.m_blockIndex ].m_type;
				if( IsTreeish( type ) )
				{
					return;
				}
			}
			if( westNeighbor.m_blockIndex != -1 )
			{
				type = m_blocks[ westNeighbor.m_blockIndex ].m_type;
				if( IsTreeish( type ) )
				{
					return;
				}
			}
			if( southNeighbor.m_blockIndex != -1 )
			{
				type = m_blocks[ southNeighbor.m_blockIndex ].m_type;
				if( IsTreeish( type ) )
				{
					return;
				}
			}
		}
		else if( ( i == 2 || i == 3 ) && trunk != BlockType::CACTUS_LOG )
		{
			if( northNeighbor.IsValid() )
			{
				Block* block = northNeighbor.GetBlock();
				type = block->m_type;
			
				if( !IsTreeish( type ) )
				{
					if( leaves == BlockType::SPRUCE_LEAVES_SNOW )
					{
						if( i == 2 )
						{
							block->m_type = BlockType::SPRUCE_LEAVES;
						}
						else if( i == 3 )
						{
							block->m_type = leaves;
						}
					}
					else
					{	
						block->m_type = leaves;
					}

					if( this != northNeighbor.m_chunk )
					{
						northNeighbor.m_chunk->m_isDirty = true;
					}
				}
			}
			if( eastNeighbor.IsValid() )
			{
				Block* block = eastNeighbor.GetBlock();
				type = block->m_type;

				if( !IsTreeish( type ) )
				{
					if( leaves == BlockType::SPRUCE_LEAVES_SNOW )
					{
						if( i == 2 )
						{
							block->m_type = BlockType::SPRUCE_LEAVES;
						}
						else if( i == 3 )
						{
							block->m_type = leaves;
						}
					}
					else
					{
						block->m_type = leaves;
					}
					
					if( this != eastNeighbor.m_chunk )
					{
						eastNeighbor.m_chunk->m_isDirty = true;
					}
				}
			}
			if( westNeighbor.IsValid() )
			{
				Block* block = westNeighbor.GetBlock();
				type = block->m_type;

				if( !IsTreeish( type ) )
				{
					if( leaves == BlockType::SPRUCE_LEAVES_SNOW )
					{
						if( i == 2 )
						{
							block->m_type = BlockType::SPRUCE_LEAVES;
						}
						else if( i == 3 )
						{
							block->m_type = leaves;
						}
					}
					else
					{
						block->m_type = leaves;
					}

					if( this != westNeighbor.m_chunk )
					{
						westNeighbor.m_chunk->m_isDirty = true;
					}
				}
			}
			if( southNeighbor.IsValid() )
			{
				Block* block = southNeighbor.GetBlock();
				type = block->m_type;

				if( !IsTreeish( type ) )
				{
					if( leaves == BlockType::SPRUCE_LEAVES_SNOW )
					{
						if( i == 2 )
						{
							block->m_type = BlockType::SPRUCE_LEAVES;
						}
						else if( i == 3 )
						{
							block->m_type = leaves;
						}
					}
					else
					{	
						block->m_type = leaves;
					}

					if( this != southNeighbor.m_chunk )
					{
						southNeighbor.m_chunk->m_isDirty = true;
					}
				}
			}
		}

		if( blockIter.m_blockIndex != -1 && m_blocks[ blockIter.m_blockIndex ].m_type == BlockType::AIR )
		{
			m_blocks[ blockIter.m_blockIndex ].m_type = trunk;
		}

		northNeighbor.m_chunk = nullptr;
		eastNeighbor.m_chunk = nullptr;
		westNeighbor.m_chunk = nullptr;
		southNeighbor.m_chunk = nullptr;
	}

	if( trunk != BlockType::CACTUS_LOG )
	{
		for( int i = 0; i < 2; i++ )
		{
			blockIter = blockIter.GetAboveNeighbor();
			if( blockIter.m_blockIndex != -1 && m_blocks[ blockIter.m_blockIndex ].m_type == BlockType::AIR )
			{
				if( leaves == BlockType::SPRUCE_LEAVES_SNOW )
				{
					if( i == 0 )
					{
						m_blocks[ blockIter.m_blockIndex ].m_type = BlockType::SPRUCE_LEAVES;
						continue;
					}
				}

				m_blocks[ blockIter.m_blockIndex ].m_type = leaves;
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
PiecewiseCurve1D Chunk::CreateContinentalHeightCurve()
{
	std::vector<SubCurve> subCurves;

	LinearCurve1D* curve1 = new LinearCurve1D( -1.f, -0.85f );
	SubCurve subCurve1 = SubCurve( -1.f, curve1 );
	subCurves.push_back( subCurve1 );

	LinearCurve1D* curve2 = new LinearCurve1D( -0.85f, -0.38f );
	SubCurve subCurve2 = SubCurve( -0.45f, curve2 );
	subCurves.push_back( subCurve2 );

	LinearCurve1D* curve3 = new LinearCurve1D( -0.38f, -0.33f );
	SubCurve subCurve3 = SubCurve( -0.42f, curve3 );
	subCurves.push_back( subCurve3 );

	LinearCurve1D* curve4 = new LinearCurve1D( -0.33f, -0.32f );
	SubCurve subCurve4 = SubCurve( -0.38f, curve4 );
	subCurves.push_back( subCurve4 );

	LinearCurve1D* curve5 = new LinearCurve1D( -0.32f, -0.3f );
	SubCurve subCurve5 = SubCurve( -0.27f, curve5 );
	subCurves.push_back( subCurve5 );

	LinearCurve1D* curve6 = new LinearCurve1D( -0.27f, -0.05f );
	SubCurve subCurve6 = SubCurve( -0.23f, curve6 );
	subCurves.push_back( subCurve6 );

	LinearCurve1D* curve7 = new LinearCurve1D( -0.05f, -0.02f );
	SubCurve subCurve7 = SubCurve( -0.22f, curve7 );
	subCurves.push_back( subCurve7 );

	LinearCurve1D* curve8 = new LinearCurve1D( -0.02f, 0.f );
	SubCurve subCurve8 = SubCurve( -0.20f, curve8 );
	subCurves.push_back( subCurve8 );

	LinearCurve1D* curve9 = new LinearCurve1D( 0.02f, 0.1f );
	SubCurve subCurve9 = SubCurve( -0.1f, curve9 );
	subCurves.push_back( subCurve9 );

	LinearCurve1D* curve10 = new LinearCurve1D( 0.1f, 0.3f );
	SubCurve subCurve10= SubCurve( 0.05f, curve10 );
	subCurves.push_back( subCurve10 );

	LinearCurve1D* curve11 = new LinearCurve1D( 0.3f, 0.4f );
	SubCurve subCurve11 = SubCurve( 0.2f, curve11 );
	subCurves.push_back( subCurve11 );

	LinearCurve1D* curve12 = new LinearCurve1D( 0.4f, 0.5f );
	SubCurve subCurve12 = SubCurve( 0.35f, curve12 );
	subCurves.push_back( subCurve12 );

	LinearCurve1D* curve13 = new LinearCurve1D( 0.5f, 0.85f );
	SubCurve subCurve13 = SubCurve( 0.65f, curve13 );
	subCurves.push_back( subCurve13 );

	LinearCurve1D* curve14 = new LinearCurve1D( 0.85f, 1.f );
	SubCurve subCurve14 = SubCurve( 0.85f, curve14 );
	subCurves.push_back( subCurve14 );

	return subCurves;
}

//-----------------------------------------------------------------------------------------------
PiecewiseCurve1D Chunk::CreateContinentalSquashCurve()
{
	std::vector<SubCurve> subCurves;

	LinearCurve1D* curve1 = new LinearCurve1D( 0.05f, 0.f );
	SubCurve subCurve1 = SubCurve( -1.f, curve1 );
	subCurves.push_back( subCurve1 );

	LinearCurve1D* curve2 = new LinearCurve1D( 0.f, 0.05f );
	SubCurve subCurve2 = SubCurve( -0.2f, curve2 );
	subCurves.push_back( subCurve2 );

	LinearCurve1D* curve3 = new LinearCurve1D( 0.05f, 0.05f );
	SubCurve subCurve3 = SubCurve( 0.05f, curve3 );
	subCurves.push_back( subCurve3 );

	LinearCurve1D* curve4 = new LinearCurve1D( 0.05f, 0.02f );
	SubCurve subCurve4 = SubCurve( 0.35f, curve4 );
	subCurves.push_back( subCurve4 );

	LinearCurve1D* curve5 = new LinearCurve1D( 0.02f, 0.0f );
	SubCurve subCurve5 = SubCurve( 0.45f, curve5 );
	subCurves.push_back( subCurve5 );

	return subCurves;
}

//-----------------------------------------------------------------------------------------------
PiecewiseCurve1D Chunk::CreateErosionHeightCurve()
{
	std::vector<SubCurve> subCurves;

	LinearCurve1D* curve1 = new LinearCurve1D( 0.2f, 0.2f );
	SubCurve subCurve1 = SubCurve( -1.f, curve1 );
	subCurves.push_back( subCurve1 );

	LinearCurve1D* curve2 = new LinearCurve1D( 0.2f, -0.2f );
	SubCurve subCurve2 = SubCurve( -0.05f, curve2 );
	subCurves.push_back( subCurve2 );

	LinearCurve1D* curve3 = new LinearCurve1D( -0.2f, -0.2f );
	SubCurve subCurve3 = SubCurve( 0.05f, curve3 );
	subCurves.push_back( subCurve3 );

	LinearCurve1D* curve4 = new LinearCurve1D( -0.2f, 0.2f );
	SubCurve subCurve4 = SubCurve( 0.35f, curve4 );
	subCurves.push_back( subCurve4 );

	LinearCurve1D* curve5 = new LinearCurve1D( 0.2f, 0.2f );
	SubCurve subCurve5 = SubCurve( 0.45f, curve5 );
	subCurves.push_back( subCurve5 );

	return subCurves;
}

//-----------------------------------------------------------------------------------------------
PiecewiseCurve1D Chunk::CreateErosionSquashCurve()
{
	std::vector<SubCurve> subCurves;

	LinearCurve1D* curve1 = new LinearCurve1D( 0.f, 0.f );
	SubCurve subCurve1 = SubCurve( -1.f, curve1 );
	subCurves.push_back( subCurve1 );

	LinearCurve1D* curve2 = new LinearCurve1D( 0.f, 0.3f );
	SubCurve subCurve2 = SubCurve( -0.05f, curve2 );
	subCurves.push_back( subCurve2 );

	LinearCurve1D* curve3 = new LinearCurve1D( 0.3f, 0.3f );
	SubCurve subCurve3 = SubCurve( 0.05f, curve3 );
	subCurves.push_back( subCurve3 );

	LinearCurve1D* curve4 = new LinearCurve1D( 0.3f, 0.f );
	SubCurve subCurve4 = SubCurve( 0.35f, curve4 );
	subCurves.push_back( subCurve4 );

	LinearCurve1D* curve5 = new LinearCurve1D( 0.f, 0.f );
	SubCurve subCurve5 = SubCurve( 0.45f, curve5 );
	subCurves.push_back( subCurve5 );

	return subCurves;
}

//-----------------------------------------------------------------------------------------------
PiecewiseCurve1D Chunk::CreatePeaksAndValleysHeightCurve()
{
	std::vector<SubCurve> subCurves;

	LinearCurve1D* curve1 = new LinearCurve1D( -0.15f, -0.15f );
	SubCurve subCurve1 = SubCurve( -1.f, curve1 );
	subCurves.push_back( subCurve1 );

	LinearCurve1D* curve2 = new LinearCurve1D( -0.15f, 0.f );
	SubCurve subCurve2 = SubCurve( -0.35f, curve2 );
	subCurves.push_back( subCurve2 );

	LinearCurve1D* curve3 = new LinearCurve1D( 0.f, 0.f );
	SubCurve subCurve3 = SubCurve( -0.4f, curve3 );
	subCurves.push_back( subCurve3 );

	LinearCurve1D* curve4 = new LinearCurve1D( 0.f, 0.15f );
	SubCurve subCurve4 = SubCurve( 0.35f, curve4 );
	subCurves.push_back( subCurve4 );

	LinearCurve1D* curve5 = new LinearCurve1D( 0.15f, 0.2f );
	SubCurve subCurve5 = SubCurve( 0.4f, curve5 );
	subCurves.push_back( subCurve5 );

	LinearCurve1D* curve6 = new LinearCurve1D( 0.2f, 0.25f );
	SubCurve subCurve6 = SubCurve( 0.6f, curve6 );
	subCurves.push_back( subCurve6 );

	LinearCurve1D* curve7 = new LinearCurve1D( 0.25f, 0.3f );
	SubCurve subCurve7 = SubCurve( 0.8f, curve7 );
	subCurves.push_back( subCurve7 );

	return subCurves;
}

//-----------------------------------------------------------------------------------------------
PiecewiseCurve1D Chunk::CreatePeaksAndValleysSquashCurve()
{
	std::vector<SubCurve> subCurves;

	LinearCurve1D* curve1 = new LinearCurve1D( 0.f, 0.f );
	SubCurve subCurve1 = SubCurve( -1.f, curve1 );
	subCurves.push_back( subCurve1 );

	LinearCurve1D* curve2 = new LinearCurve1D( 0.f, -0.05f );
	SubCurve subCurve2 = SubCurve( 0.35f, curve2 );
	subCurves.push_back( subCurve2 );

	LinearCurve1D* curve3 = new LinearCurve1D( -0.05f, -0.1f );
	SubCurve subCurve3 = SubCurve( 0.4f, curve3 );
	subCurves.push_back( subCurve3 );

	LinearCurve1D* curve4 = new LinearCurve1D( -0.1f, -0.15f );
	SubCurve subCurve4 = SubCurve( 0.6f, curve4 );
	subCurves.push_back( subCurve4 );

	LinearCurve1D* curve5 = new LinearCurve1D( -0.1f, -0.3f );
	SubCurve subCurve5 = SubCurve( 0.8f, curve5 );
	subCurves.push_back( subCurve5 );

	return subCurves;
}

//-----------------------------------------------------------------------------------------------
bool Chunk::ReplaceBlockType( Block& block, BiomeType biome, int height, float temperature, int index )
{
	BlockType type = block.m_type;
	bool isDirt = true;

	switch( biome )
	{
		case BiomeType::OCEAN:
			isDirt = false;
			if( height > SEA_LEVEL )
			{
				type = BlockType::SAND;
				BlockIterator blockIter = BlockIterator( this, index );
				int currHeight = height;
				while( currHeight > SEA_LEVEL )
				{
					currHeight--;
					blockIter = blockIter.GetBelowNeighbor();
					if( IsStoneish( m_blocks[ blockIter.m_blockIndex ].m_type ) )
					{
						m_blocks[ blockIter.m_blockIndex ].m_type = BlockType::SAND;
					}
					else
					{
						break;
					}
				}

			}
			else if( height == SEA_LEVEL )
			{
				type = BlockType::WATER;
			}
			else
			{
				type = BlockType::DIRT;
			}
			break;

		case BiomeType::DEEP_OCEAN:
			isDirt = false;
			if( height > SEA_LEVEL )
			{
				if( temperature < TEMPERATURE_LEVEL_2 )
				{
					type = BlockType::SNOW;
					BlockIterator blockIter = BlockIterator( this, index );
					int currHeight = height;
					while( currHeight > SEA_LEVEL )
					{
						currHeight--;
						blockIter = blockIter.GetBelowNeighbor();
						if( IsStoneish( m_blocks[ blockIter.m_blockIndex ].m_type ) )
						{
							m_blocks[ blockIter.m_blockIndex ].m_type = BlockType::SNOW;
						}
						else
						{
							break;
						}
					}
				}
				else
				{
					type = BlockType::SAND;
					BlockIterator blockIter = BlockIterator( this, index );
					int currHeight = height;
					while( currHeight > SEA_LEVEL )
					{
						currHeight--;
						blockIter = blockIter.GetBelowNeighbor();
						if( IsStoneish( m_blocks[ blockIter.m_blockIndex ].m_type ) )
						{
							m_blocks[ blockIter.m_blockIndex ].m_type = BlockType::SAND;
						}
						else
						{
							break;
						}
					}
				}
			}
			else if( height == SEA_LEVEL )
			{
				if( temperature < TEMPERATURE_LEVEL_2 )
				{
					type = BlockType::ICE;
				}
			}
			break;

		case BiomeType::FROZEN_OCEAN:
			isDirt = false;
			if( height > SEA_LEVEL )
			{
				type = BlockType::SNOW;
				BlockIterator blockIter = BlockIterator( this, index );
				int currHeight = height;
				while( currHeight > SEA_LEVEL )
				{
					currHeight--;
					blockIter = blockIter.GetBelowNeighbor();
					if( IsStoneish( m_blocks[ blockIter.m_blockIndex ].m_type ) )
					{
						m_blocks[ blockIter.m_blockIndex ].m_type = BlockType::SNOW;
					}
					else
					{
						break;
					}
				}
			}
			else if( height == SEA_LEVEL )
			{
				type = BlockType::ICE;
			}
			break;

		case BiomeType::BEACH:
			type = BlockType::SAND;
			break;

		case BiomeType::SNOWY_BEACH:
			type = BlockType::SNOW;
			break;

		case BiomeType::DESERT:
			if( type != BlockType::WATER )
			{
				type = BlockType::SAND;
			}
			break;

		case BiomeType::SAVANNA:
			if( type != BlockType::WATER )
			{
				type = BlockType::GRASS_YELLOW;
			}
			break;

		case BiomeType::PLAINS:
			if( type != BlockType::WATER )
			{
				type = BlockType::GRASS_LIGHT;
			}
			break;

		case BiomeType::SNOWY_PLAINS:
			if( type != BlockType::WATER )
			{
				type = BlockType::SNOW;
			}
			else
			{
				type = BlockType::ICE;
			}
			break;

		case BiomeType::FOREST:
			if( type != BlockType::WATER )
			{
				type = BlockType::GRASS;
			}
			break;

		case BiomeType::JUNGLE:
			if( type != BlockType::WATER )
			{
				type = BlockType::GRASS_DARK;
			}
			break;

		case BiomeType::TAIGA:
			if( type != BlockType::WATER )
			{
				type = BlockType::GRASS_LIGHT;
			}
			break;

		case BiomeType::SNOWY_TAIGA:
			if( type != BlockType::WATER )
			{
				type = BlockType::SNOW;
			}
			else
			{
				type = BlockType::ICE;
			}
			break;

		case BiomeType::STONY_PEAKS:
			isDirt = false;
			break;

		case BiomeType::SNOWY_PEAKS:
			isDirt = false;
			if( type != BlockType::WATER )
			{
				type = BlockType::SNOW;
			}
			else
			{
				type = BlockType::ICE;
			}
			break;
	}

	block.m_type = type;
	return isDirt;
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetBiomeType( float continentalness, float erosion, float peaksValleys, float temperature, float humidity )
{
	InlandType inlandType;
	if( continentalness < CONTINENT_LEVEL_0 )
	{
		inlandType = InlandType::DEEP_OCEAN;
	}
	else if( continentalness >= CONTINENT_LEVEL_0 && continentalness < CONTINENT_LEVEL_1 )
	{
		inlandType = InlandType::OCEAN;
	}
	else if( continentalness >= CONTINENT_LEVEL_1 && continentalness < CONTINENT_LEVEL_2 )
	{
		inlandType = InlandType::COAST;
	}
	else if( continentalness >= CONTINENT_LEVEL_2 && continentalness < CONTINENT_LEVEL_3 )
	{
		inlandType = InlandType::NEAR_INLAND;
	}
	else if( continentalness >= CONTINENT_LEVEL_3 && continentalness < CONTINENT_LEVEL_4 )
	{
		inlandType = InlandType::MID_INLAND;
	}
	else
	{
		inlandType = InlandType::FAR_INLAND;
	}

	switch( inlandType )
	{
		case InlandType::DEEP_OCEAN:
			return GetDeepOceanBiome( temperature );
			break;

		case InlandType::OCEAN:
			return GetOceanBiome( temperature );
			break;

		case InlandType::COAST:
			return GetCoastalBiome( erosion, peaksValleys, temperature, humidity );
			break;

		case InlandType::NEAR_INLAND:
			return GetNearInlandBiome( erosion, peaksValleys, temperature, humidity );
			break;

		case InlandType::MID_INLAND:
			return GetMidInlandBiome( erosion, peaksValleys, temperature, humidity );
			break;

		case InlandType::FAR_INLAND:
			return GetFarInlandBiome( erosion, peaksValleys, temperature, humidity );
			break;
	}

	ERROR_AND_DIE( "Error: Somehow a biome wasn't selected" );
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetCoastalBiome( float erosion, float peaksValleys, float temperature, float humidity )
{
	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_1 )
	{
		return GetBeachBiome( temperature );
	}

	if( peaksValleys >= PEAKS_AND_VALLEYS_LEVEL_1 && peaksValleys < PEAKS_AND_VALLEYS_LEVEL_2 )
	{
		if( erosion < EROSION_LEVEL_2 || erosion >= EROSION_LEVEL_4 )
		{
			return GetBeachBiome( temperature );
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys >= PEAKS_AND_VALLEYS_LEVEL_2 && peaksValleys < PEAKS_AND_VALLEYS_LEVEL_3 )
	{
		return GetMiddleBiome( temperature, humidity );
	}

	if( erosion < EROSION_LEVEL_0 )
	{
		if( temperature <= TEMPERATURE_LEVEL_2 )
		{
			return BiomeType::SNOWY_PEAKS;
		}
		
		return BiomeType::STONY_PEAKS;
	}

	if( erosion < EROSION_LEVEL_1 )
	{
		if( temperature > TEMPERATURE_LEVEL_3 )
		{
			return GetBadlandBiome( humidity );
		}		
	}

	return GetMiddleBiome( temperature, humidity );
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetNearInlandBiome( float erosion, float peaksValleys, float temperature, float humidity )
{
	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_1 )
	{
		if( temperature >= TEMPERATURE_LEVEL_3 )
		{
			return GetBadlandBiome( humidity );
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_2 )
	{
		if( erosion < EROSION_LEVEL_1 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_3 )
	{
		if( erosion >= EROSION_LEVEL_0 && erosion < EROSION_LEVEL_1 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( erosion < EROSION_LEVEL_0 )
	{
		if( temperature <= TEMPERATURE_LEVEL_2 )
		{
			return BiomeType::SNOWY_PEAKS;
		}

		return BiomeType::STONY_PEAKS;
	}

	if( erosion < EROSION_LEVEL_1 )
	{
		if( temperature > TEMPERATURE_LEVEL_3 )
		{
			return GetBadlandBiome( humidity );
		}
	}

	return GetMiddleBiome( temperature, humidity );
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetMidInlandBiome( float erosion, float peaksValleys, float temperature, float humidity )
{
	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_0 )
	{
		if( temperature >= TEMPERATURE_LEVEL_3 )
		{
			return GetBadlandBiome( humidity );
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_1 )
	{
		if( erosion < EROSION_LEVEL_3 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_2 )
	{
		if( erosion < EROSION_LEVEL_4 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_3 )
	{
		if( erosion < EROSION_LEVEL_0 )
		{
			if( temperature < TEMPERATURE_LEVEL_2 )
			{
				return BiomeType::SNOWY_PEAKS;
			}

			return BiomeType::STONY_PEAKS;
		}

		if( erosion > EROSION_LEVEL_2 && erosion < EROSION_LEVEL_3 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( erosion < EROSION_LEVEL_1 )
	{
		if( temperature < TEMPERATURE_LEVEL_2 )
		{
			return BiomeType::SNOWY_PEAKS;
		}

		return BiomeType::STONY_PEAKS;
	}

	if( erosion >= EROSION_LEVEL_3 && erosion < EROSION_LEVEL_4 )
	{
		if( temperature >= TEMPERATURE_LEVEL_3 )
		{
			return GetBadlandBiome( humidity );
		}
	}

	return GetMiddleBiome( temperature, humidity );
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetFarInlandBiome( float erosion, float peaksValleys, float temperature, float humidity )
{
	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_0 )
	{
		if( temperature >= TEMPERATURE_LEVEL_3 )
		{
			return GetBadlandBiome( humidity );
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_1 )
	{
		if( erosion < EROSION_LEVEL_3 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_2 )
	{
		if( erosion < EROSION_LEVEL_1 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		if( erosion >= EROSION_LEVEL_3 && erosion < EROSION_LEVEL_4 )
		{
			if( temperature >= TEMPERATURE_LEVEL_3 )
			{
				return GetBadlandBiome( humidity );
			}
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( peaksValleys < PEAKS_AND_VALLEYS_LEVEL_3 )
	{
		if( erosion < EROSION_LEVEL_0 )
		{
			if( temperature < TEMPERATURE_LEVEL_2 )
			{
				return BiomeType::SNOWY_PEAKS;
			}

			return BiomeType::STONY_PEAKS;
		}

		return GetMiddleBiome( temperature, humidity );
	}

	if( erosion < EROSION_LEVEL_1 )
	{
		if( temperature < TEMPERATURE_LEVEL_2 )
		{
			return BiomeType::SNOWY_PEAKS;
		}

		return BiomeType::STONY_PEAKS;
	}

	return GetMiddleBiome( temperature, humidity );
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetBeachBiome( float temperature )
{
	if( temperature < TEMPERATURE_LEVEL_0 )
	{
		return BiomeType::SNOWY_BEACH;
	}

	if( temperature >= TEMPERATURE_LEVEL_0 && temperature < TEMPERATURE_LEVEL_3 )
	{
		return BiomeType::BEACH;
	}

	return BiomeType::DESERT;
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetBadlandBiome( float humdity )
{
	if( humdity < HUMIDITY_LEVEL_2 )
	{
		return BiomeType::DESERT;
	}
	
	return BiomeType::SAVANNA;
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetMiddleBiome( float temperature, float humidity )
{
	if( temperature < TEMPERATURE_LEVEL_0 )
	{
		if( humidity < HUMIDITY_LEVEL_1 )
		{
			return BiomeType::SNOWY_PLAINS;
		}

		if( humidity < HUMIDITY_LEVEL_3 )
		{
			return BiomeType::SNOWY_TAIGA;
		}

		return BiomeType::TAIGA;
	}

	if( temperature < TEMPERATURE_LEVEL_1 )
	{
		if( humidity < HUMIDITY_LEVEL_1 )
		{
			return BiomeType::PLAINS;
		}

		if( humidity < HUMIDITY_LEVEL_2 )
		{
			return BiomeType::FOREST;
		}

		return BiomeType::TAIGA;
	}

	if( temperature < TEMPERATURE_LEVEL_2 )
	{
		if( humidity < HUMIDITY_LEVEL_1 )
		{
			return BiomeType::PLAINS;
		}

		if( humidity < HUMIDITY_LEVEL_3 )
		{
			return BiomeType::FOREST;
		}

		return BiomeType::JUNGLE;
	}

	if( temperature < TEMPERATURE_LEVEL_3 )
	{
		if( humidity < HUMIDITY_LEVEL_1 )
		{
			return BiomeType::SAVANNA;
		}

		if( humidity < HUMIDITY_LEVEL_2 )
		{
			return BiomeType::PLAINS;
		}

		return BiomeType::JUNGLE;
	}

	return BiomeType::DESERT;
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetOceanBiome( float temperature )
{
	if( temperature < TEMPERATURE_LEVEL_0 )
	{
		return BiomeType::FROZEN_OCEAN;
	}

	return BiomeType::OCEAN;
}

//-----------------------------------------------------------------------------------------------
BiomeType Chunk::GetDeepOceanBiome( float temperature )
{
	if( temperature < TEMPERATURE_LEVEL_0 )
	{
		return BiomeType::FROZEN_OCEAN;
	}

	return BiomeType::DEEP_OCEAN;
}

//-----------------------------------------------------------------------------------------------
bool Chunk::IsStoneish( BlockType type )
{
	if( type == BlockType::STONE )
	{
		return true;
	}
	if( type == BlockType::COAL )
	{
		return true;
	}
	if( type == BlockType::IRON )
	{
		return true;
	}
	if( type == BlockType::GOLD )
	{
		return true;
	}
	if( type == BlockType::DIAMOND )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------------------------
bool Chunk::IsTreeish( BlockType type )
{
	if( type == BlockType::ACACIA_LOG )
	{
		return true;
	}
	if( type == BlockType::ACACIA_LEAVES )
	{
		return true;
	}
	if( type == BlockType::BIRCH_LOG )
	{
		return true;
	}
	if( type == BlockType::BIRCH_LEAVES )
	{
		return true;
	}
	if( type == BlockType::JUNGLE_LOG )
	{
		return true;
	}
	if( type == BlockType::JUNGLE_LEAVES )
	{
		return true;
	}
	if( type == BlockType::OAK_LOG )
	{
		return true;
	}
	if( type == BlockType::OAK_LEAVES )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LOG )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LEAVES )
	{
		return true;
	}
	if( type == BlockType::CACTUS_LOG )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LEAVES_SNOW )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------------------------
bool Chunk::IsLog( BlockType type )
{
	if( type == BlockType::ACACIA_LOG )
	{
		return true;
	}
	if( type == BlockType::BIRCH_LOG )
	{
		return true;
	}
	if( type == BlockType::JUNGLE_LOG )
	{
		return true;
	}
	if( type == BlockType::OAK_LOG )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LOG )
	{
		return true;
	}
	if( type == BlockType::CACTUS_LOG )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------------------------
bool Chunk::IsLeaf( BlockType type )
{
	if( type == BlockType::ACACIA_LEAVES )
	{
		return true;
	}
	if( type == BlockType::BIRCH_LEAVES )
	{
		return true;
	}
	if( type == BlockType::JUNGLE_LEAVES )
	{
		return true;
	}
	if( type == BlockType::OAK_LEAVES )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LEAVES )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LEAVES_SNOW )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------------------------
bool Chunk::IsSnowy( BlockType type )
{
	if( type == BlockType::SNOW )
	{
		return true;
	}
	if( type == BlockType::SPRUCE_LEAVES_SNOW )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------------------------
BlockType Chunk::GetLeafTypeFromLog( BlockType logType, bool isSnowy )
{
	if( logType == BlockType::ACACIA_LOG )
	{
		return BlockType::ACACIA_LEAVES;
	}
	if( logType == BlockType::BIRCH_LOG )
	{
		return BlockType::BIRCH_LEAVES;
	}
	if( logType == BlockType::JUNGLE_LOG )
	{
		return BlockType::JUNGLE_LEAVES;
	}
	if( logType == BlockType::OAK_LOG )
	{
		return BlockType::OAK_LEAVES;
	}
	if( logType == BlockType::SPRUCE_LOG )
	{
		if( isSnowy )
		{
			return BlockType::SPRUCE_LEAVES_SNOW;
		}
		else
		{
			return BlockType::SPRUCE_LEAVES;
		}
	}
	if( logType == BlockType::CACTUS_LOG )
	{
		return BlockType::CACTUS_LOG;
	}

	return BlockType::AIR;
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddDebug()
{
	float globalCoordX = static_cast<float>( m_coords.x * 16 );
	float globalCoordY = static_cast<float>( m_coords.y * 16 );

	Vec3 bbLeft = Vec3( globalCoordX, globalCoordY, 0.f );
	Vec3 bbRight = Vec3( globalCoordX + 16.f, globalCoordY, 0.f );
	Vec3 btRight = Vec3( globalCoordX + 16.f, globalCoordY + 16.f, 0.f );
	Vec3 btLeft = Vec3( globalCoordX, globalCoordY + 16.f, 0.f );

	Vec3 tbLeft = Vec3( globalCoordX, globalCoordY, CHUNK_MAX_Z );
	Vec3 tbRight = Vec3( globalCoordX + 16.f, globalCoordY, CHUNK_MAX_Z );
	Vec3 ttRight = Vec3( globalCoordX + 16.f, globalCoordY + 16.f, CHUNK_MAX_Z );
	Vec3 ttLeft = Vec3( globalCoordX, globalCoordY + 16.f, CHUNK_MAX_Z );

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

	unsigned int numDebugVertices = static_cast<unsigned int>( m_debugVertices.size() );
	unsigned int numDebugIndices = static_cast<unsigned int>( m_debugIndices.size() );
	g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), numDebugVertices * sizeof( Vertex ), m_debugVBO );
	g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), numDebugIndices * sizeof( unsigned int ), m_debugIBO );
}
