//
//  ArtifactMiniBoard.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ArtifactDisplayBoard.h"

bool ArtifactMiniBoard::IsMiniBoard()
{
	return true;
}

bool ArtifactMiniBoard::CanSaveGameState()
{
	return false;
}

void ArtifactMiniBoard::InitBoard()
{
	if (!m_animationMgr.IsValid())
	{
		m_animationMgr = AnimationMgr::Create()->GetPtr();
		m_animationMgr->ResetTime();
	}
	for (int i = 0; i < MAX_GRIDSIZEY; i++)
		m_plantRow[i] = PLANTROW_NORMAL;
	if (m_gridSizeY != 6)
		m_plantRow[5] = PLANTROW_DIRT;
	for (int x = 0; x < m_gridSizeX; x++)
		for (int y = 0; y < m_gridSizeY; y++)
			SetGridSquareType(x, y, GRIDSQUARE_GRASS);
	m_boardState = BOARDSTATE_PLAYING_LEVEL;
	EnableGridItems();
	InitPlantGroupSystem();
}
