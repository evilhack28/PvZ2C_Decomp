//
//  ActionUnlockNodesSequence.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "WorldMapActions.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ActionUnlockNodesSequence);

void ActionUnlockNodesSequence::onNotifyLoadedWorldResources()
{
	ActionUnlockNodesSequence::PerformInstantSetup();
}

void ActionUnlockNodesSequence::End()
{
	WorldMapAction::RestorePrevInput();
}

void ActionUnlockNodesSequence::onMapPathEnded()
{
	m_activePaths--;
}

void ActionUnlockNodesSequence::onMapPathStarted()
{
	m_activePaths++;
}
