//
//  WorldMap_Minimap.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "LawnApp.h"
#include "PlayerInfo.h"
#include "PrimeText_Game.h"
#include "ProfileMgr.h"
#include "ReflectionBuilder.h"
#include "WorldData.h"
#include "WorldMap.h"
#include "WorldMapUtils.h"
#include "WorldMap_Minimap.h"

static int ScaleNum(int i_num)
{
	return ((ScaledApp*)gSexyApp)->ScaleNum(i_num);
}

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_MINIMAP_KEY("IMAGE_UI_HUD_MINIMAP_KEY");

/////////////// Lifecycle ///////////////

WorldMap_Minimap::WorldMap_Minimap()
{
	m_transformsNeedUpdate = 1;
}

WorldMap_Minimap::~WorldMap_Minimap()
{
}

/////////////// Transforms ///////////////

Rect WorldMap_Minimap::getMinimapRect()
{
	return Rect(10, 50, GetWidth() - 20.0f, GetHeight() - 60.0f);
}

void WorldMap_Minimap::calcTransforms()
{
	WorldMapList* mapList = gLawnApp->GetWorldMapList();
	Rect rect = getMinimapRect();
	FPoint offset;
	float scale;

	float mapWidth = mapList->MapResourceGridWidth;
	float mapHeight = mapList->MapResourceGridHeight;
	float rectWidth = rect.mWidth;
	float rectHeight = rect.mHeight;
	if (mapWidth / mapHeight < rectWidth / rectHeight)
	{
		scale = rectHeight / (mapHeight * 600);
		offset.mX = (rectWidth - mapList->MapResourceGridWidth * 600 * scale) * 0.5f;
	}
	else
	{
		scale = rectWidth / (mapWidth * 600);
		offset.mY = (rectHeight - mapList->MapResourceGridHeight * 600 * scale) * 0.5f;
	}

	m_worldToMinimap.Translate(-mapList->MapResourceGridOffsetX, -mapList->MapResourceGridOffsetY);
	m_worldToMinimap.Scale(scale, scale);
	m_worldToMinimap.Translate(rect.mX + offset.mX, rect.mY + offset.mY);
}

/////////////// Drawing ///////////////

void WorldMap_Minimap::Draw(Graphics* i_g)
{
	if (m_transformsNeedUpdate)
	{
		calcTransforms();
		m_transformsNeedUpdate = false;
	}

	SuperClass::Draw(i_g);
	GraphicsAutoState autoState(i_g);
	translateToWidgetPosition(i_g);

	const WorldMapList* mapList = WorldMapUtils::GetWorldMapList();
	for (size_t i = 0; i < mapList->MapList.size(); i++)
	{
		WorldData* worldData = WorldMapUtils::GetWorldData()->FindWorldDataByIndexInMapList(i);
		if (worldData && worldData->m_boundingRect.mWidth)
		{
			if (gLawnApp->GetWorldMap()->GetCurrentWorld() == worldData)
			{
				i_g->SetColor(Color(Color::White));
				FONT_WORLDMAP_MINIMAP->DrawString_Paragraph(i_g, 0.0f, ScaleNum(20), GetWidth(), Sexy::PrimeTypeface::ParagraphHeightUnlimited, Sexy::StringToSexyString(worldData->m_worldName), EA::Text::kHADefault, EA::Text::kVADefault, Color::White);

				SexyString keys = Sexy::StrFormat(L"x %d", ProfileMgr::GetInstance().GetCurrentProfile()->GetNumKeys(worldData->m_worldName));
				FONT_WORLDMAP_MINIMAP->DrawString_Simple(i_g, 0.0f, ScaleNum(40), keys, Color::White);

				int textWidth = FONT_WORLDMAP_MINIMAP->StringWidth(keys);
				int totalWidth = textWidth + 10 + IMAGE_UI_HUD_MINIMAP_KEY->mWidth;
				i_g->DrawImage(IMAGE_UI_HUD_MINIMAP_KEY, (GetWidth() - static_cast<float>(totalWidth)) * 0.5f, ScaleNum(28));
				int textX = (GetWidth() - static_cast<float>(totalWidth)) * 0.5f + (IMAGE_UI_HUD_MINIMAP_KEY->mWidth + 10.0f);
				FONT_WORLDMAP_MINIMAP->DrawString_Simple(i_g, textX, ScaleNum(38), keys, Color::White);
			}
		}
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(WorldMap_Minimap);

void WorldMap_Minimap::OnMouseUp(const int i_mouseX, const int i_mouseY)
{
}
