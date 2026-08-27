#pragma once
#include "Game/Gameplay/Chunk.hpp"


//-----------------------------------------------------------------------------------------------
class Texture;

//-----------------------------------------------------------------------------------------------
class World
{
public:
	World();
	~World();

	void Update();
	void Render() const;

public:
	Chunks m_chunks;
	Texture* m_chunkTexture = nullptr;
	
private:
	VertexList m_debugVertices;
	IndexList m_debugIndices;

	VertexBuffer* m_debugVBO;
	IndexBuffer* m_debugIBO;

	bool m_drawDebug = false;
};