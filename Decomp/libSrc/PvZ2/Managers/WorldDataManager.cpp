//
//  WorldDataManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "WorldData.h"
#include "WorldMapUtils.h"
#include "LawnApp.h"

/////////////// Lookup ///////////////

MapEventItem* WorldDataManager::FindEventByName(const std::string& i_eventName) const
{
	return FindEventOfTypeByName(MAPEVENT_NONE, i_eventName);
}

MapEventItem* WorldDataManager::FindEventByDataName(const std::string& i_dataName) const
{
	return FindEventOfTypeByDataName(MAPEVENT_NONE, i_dataName);
}

MapEventItem* WorldDataManager::FindEventByLevelName(const std::string& i_levelName) const
{
	return FindEventOfTypeByDataName(MAPEVENT_LEVEL_ENTRANCE, i_levelName);
}

/////////////// Accessors ///////////////

int WorldDataManager::GetWorldDataCount() const
{
	return m_worldDataList.size();
}

WorldData* WorldDataManager::GetWorldDataByIdx(int i_idx) const
{
	return m_worldDataList[i_idx];
}

bool WorldDataManager::IsValidWorldId(int i_worldID)
{
	const WorldMapList* worldMapList = WorldMapUtils::GetWorldMapList();
	return worldMapList && worldMapList->GetMapListNodeById(i_worldID) != NULL;
}

WorldDataManager::WorldDataManager()
{
}

/////////////// Data ///////////////

void WorldDataManager::clearData()
{
	for (int i = 0; i < m_worldDataList.size(); i++)
		delete m_worldDataList[i];
	m_worldDataList.clear();

	for (int i = 0; i < m_loadedWorldMapPackageGroups.size(); i++)
		gLawnApp->DeleteGroup(m_loadedWorldMapPackageGroups[i]);
	m_loadedWorldMapPackageGroups.clear();
}

void WorldDataManager::RebuildWorldData()
{
	clearData();
	const WorldMapList* worldMapList = WorldMapUtils::GetWorldMapList();
	std::vector<MapListNode>::const_iterator it = worldMapList->MapList.begin();
	std::vector<MapListNode>::const_iterator end = worldMapList->MapList.end();
	for (; it != end; ++it)
	{
		const std::string& worldName = (*it).MapName;
		if (worldMapList->IsWorldEnabled(worldName))
		{
			std::string groupName = Sexy::StrFormat("WorldPackages_%s", worldName.c_str());
			if (gLawnApp->mResourceManager->GetResourceGroupNamed(groupName))
			{
				gLawnApp->LoadGroup(groupName);
				m_loadedWorldMapPackageGroups.push_back(groupName);
			}
			WorldData* worldData = WorldMapUtils::LoadSerializedMapData(worldName, WorldMapUtils::FILTER_Active);
			m_worldDataList.push_back(worldData);
		}
	}
	RemapWorldMapEvents();
}

void WorldDataManager::RemapWorldMapEvents()
{
	std::string aName;
	std::map<std::string, MapEventItem*> anEventMap;
	for (size_t i = 0; i < m_worldDataList.size(); i++)
	{
		WorldData* aWorldData = m_worldDataList[i];
		aWorldData->m_worldResourcesData = (WorldResourcesData*)&WorldMapUtils::GetWorldMapList()->GetMapListNodeByName(aWorldData->m_worldName)->WorldResources;
		for (size_t j = 0; j < aWorldData->m_mapPieces.size(); j++)
		{
			MapEventItem* anEvent = &aWorldData->m_mapPieces[j];
			anEvent->ResetPointers();
			anEvent->SetWorldDataPtr(aWorldData);
			anEventMap[anEvent->GetName()] = anEvent;
		}
		for (size_t j = 0; j < aWorldData->m_eventList.size(); j++)
		{
			MapEventItem* anEvent = &aWorldData->m_eventList[j];
			anEvent->ResetPointers();
			anEvent->SetWorldDataPtr(aWorldData);
			anEventMap[anEvent->GetName()] = anEvent;
		}
	}

	std::map<std::string, MapEventItem*>::iterator it = anEventMap.begin();
	for (; it != anEventMap.end(); ++it)
	{
		MapEventItem* anEvent = (*it).second;
		aName = anEvent->GetVisibleFrom();
		if (aName.size() > 0)
		{
			if (anEventMap.find(aName) != anEventMap.end())
				anEvent->SetVisibleFromPtr(anEventMap[aName]);
			else
				anEvent->SetVisibleFrom("");
		}
		aName = anEvent->GetUnlockedFrom();
		if (aName.size() > 0)
		{
			if (anEventMap.find(aName) != anEventMap.end())
				anEvent->SetUnlockedFromPtr(anEventMap[aName]);
			else
				anEvent->SetUnlockedFrom("");
		}
		aName = anEvent->GetParentEvent();
		if (aName.size() > 0)
		{
			if (anEventMap.find(aName) != anEventMap.end())
			{
				anEvent->SetParentEventPtr(anEventMap[aName]);
				if (anEvent->GetUnlockedFromPtr() == NULL)
					anEvent->SetUnlockedFromPtr(anEvent->GetParentEventPtr());
			}
			else
				anEvent->SetParentEvent("");
		}
	}

	for (it = anEventMap.begin(); it != anEventMap.end(); ++it)
	{
		MapEventItem* anEvent = (*it).second;
		MapEventItem* aParent = anEvent->GetParentEventPtr();
		if (aParent)
		{
			if (anEvent->GetVisibleFromPtr() == NULL)
				anEvent->SetVisibleFromPtr(aParent->GetUnlockedFromPtr());
		}
	}
}
