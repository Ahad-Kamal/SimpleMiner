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
};