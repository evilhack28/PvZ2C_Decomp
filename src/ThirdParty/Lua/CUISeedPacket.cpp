//
//  CUISeedPacket.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Graphics.h"

#include "LuaEngine/CUISeedPacket.h"
#include "GameCommon.h"
#include "SeedPacketUtils.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUISeedPacket::CUISeedPacket()
{
	m_itemType = 0;
}

CUISeedPacket::~CUISeedPacket()
{
}

/////////////// Accessors ///////////////

void CUISeedPacket::SetGameItem(int i_itemId)
{
	GAME_ITEM_INFO info = GetGameItemInfo(i_itemId);
	if (info.m_nId != i_itemId)
		return;

	m_itemType = info.m_nTypeSet;
	m_typeName = info.m_strTypeName;
}

void CUISeedPacket::SetPlantPieceType(const char* i_typeName)
{
	if (i_typeName)
	{
		m_itemType = FIND_ITEM_SET_PLANT_CHIP;
		m_typeName = i_typeName;
	}
}

/////////////// Draw ///////////////

void CUISeedPacket::Draw(Graphics* g)
{
	switch (m_itemType)
	{
	case FIND_ITEM_SET_PLANT:
		DrawPacketRenderData(g, SeedPacketUtils::GetInstance().GetPlantPacketRenderData(m_typeName), mWidth, mHeight);
		break;
	case FIND_ITEM_SET_PLANT_CHIP:
		DrawPacketRenderData(g, SeedPacketUtils::GetInstance().GetPlantPiecePacketRenderData(m_typeName), mWidth, mHeight);
		break;
	}
}
