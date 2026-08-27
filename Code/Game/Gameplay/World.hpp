#pragma once
#include "Game/Gameplay/Chunk.hpp"


//-----------------------------------------------------------------------------------------------
class World
{
public:
	World();

	void Update();
	void Render() const;

public:
	Chunks m_chunks;

};