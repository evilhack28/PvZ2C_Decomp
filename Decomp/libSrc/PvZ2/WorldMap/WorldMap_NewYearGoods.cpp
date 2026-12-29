//
//  WorldMap_NewYearGoods.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-14.
//

#include "SexyAppFramework/Common.h"

#include "ActivityManager.h"
#include "ReflectionBuilder.h"
#include "UINewYearGoods.h"
#include "WorldMap_TurnChangeButton.h"

namespace RiftUtils { bool IsWorldMapButtonsEnabled(); }

/////////////// Lifecycle ///////////////

WorldMap_NewYearGoods::WorldMap_NewYearGoods()
{
	SetImageNormal("IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_NEWYEARGOODS");
}

WorldMap_NewYearGoods::~WorldMap_NewYearGoods()
{
}

/////////////// Logic ///////////////

bool WorldMap_NewYearGoods::CheckActivated()
{
	if (!RiftUtils::IsWorldMapButtonsEnabled())
	{
		SetVisible(false);
		return false;
	}
	ActiveItem item = gActivityManager->GetActiveItem(Activity_NewYearGoods);
	SetVisible(item.m_bOpen);
	return item.m_bOpen;
}

void WorldMap_NewYearGoods::onButtonClicked()
{
	gActivityManager->Request(Activity_NewYearGoods, true, false);
	m_bRequested = true;
}

void WorldMap_NewYearGoods::onNotifyRefreshActivityListReal(bool i_success, const std::set<int>& changeList)
{
	if (i_success && changeList.find(Activity_NewYearGoods) != changeList.end() && m_bRequested)
		UISingletonDialog<UINewYearGoods>::ShowDialog();
	m_bRequested = false;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(WorldMap_NewYearGoods);

void WorldMap_NewYearGoods::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_NewYearGoods);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(WorldMap_TurnChangeButton);

	REFLECTION_CLASSBUILDER_END(WorldMap_NewYearGoods);
}
