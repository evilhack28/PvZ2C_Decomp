//
//  UniverseMap.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "UniverseMap.h"
#include "ReflectionBuilder.h"
#include "UniverseMap.h"

/////////////// Accessors ///////////////

bool UniverseMap::GetHasEnteredUniverseFlag() const
{
	return m_hasEnteredUniverse;
}

bool UniverseMap::IsLoaded()
{
	return getState() != UM_Loading;
}

/////////////// Logic ///////////////

void UniverseMap::SlideInWorldBank()
{
}

void UniverseMap::onWorldPreviewButtonPressed()
{
}

void UniverseMap::initLoadingResourcesGroupList()
{
}

void UniverseMap::DrawOverlay(Graphics* i_g)
{
}

void UniverseMap::DrawMapLines(Graphics* i_g)
{
}

void UniverseMap::ScrollTargetReached(Sexy::ScrollWidget* i_scrollWidget)
{
}

void UniverseMap::onStargatePurchased(const MapEventItem* i_props)
{
	 UniverseMap::syncButtonStates();
}

void UniverseMap::ScrollTargetInterrupted(Sexy::ScrollWidget* i_scrollWidget)
{
}

bool UniverseMap::NeedPlayTargetWorldRevealedAnim(const std::string& i_world)
{
	return false;
}

void UniverseMap::KeyChar(SexyChar i_char)
{
}

void UniverseMap::KeyDown(KeyCode i_key)
{
}

void UniverseMap::MouseMove(const int i_mouseX, const int i_mouseY)
{
}

UniverseMapState UniverseMap::getState() const
{
	return m_stateMachine.GetState();
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(UniverseMap);

void UniverseMap::setStateHelper(const StateDefinition<UniverseMapState>& i_newStateDefinition)
{
	if (m_stateMachine.SetState(i_newStateDefinition))
	{
		m_stateEnterTime = PVZ_T();
	}
}

void UniverseMap::updateState_Loading()
{
	if (checkLoadComplete())
	{
		CompleteLoad();
	}
}

bool UniverseMap::NeedPlayTargetWorldUnlockAnim(const std::string& i_projectile)
{
	for (size_t i = 0; i < m_currentWorldAnims.size(); i++)
	{
		if (m_currentWorldAnims[i] == i_projectile)
			return true;
	}
	return false;
}

void UniverseMap::addToLoadingResourcesGroupList(const std::string& i_groupName)
{
	if (std::find(m_loadingResourcesList.begin(), m_loadingResourcesList.end(), i_groupName) == m_loadingResourcesList.end())
	{
		m_loadingResourcesList.push_back(i_groupName);
	}
}
