//
//  CustomLevelShopMgr.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "CustomLevelShop.h"
#include "NameMapperEnum.h"
#include "PlayerInfo.h"
#include "ProfileMgr.h"

/////////////// Lifecycle ///////////////

CustomLevelShopMgr::CustomLevelShopMgr()
{
	m_nCurBuyCost = 0;
	m_nZMatchTicket = 0;
	m_nTicketHard = 0;
}

CustomLevelShopMgr::~CustomLevelShopMgr()
{
}

/////////////// Accessors ///////////////

int CustomLevelShopMgr::GetCointDeltaCount(int coin_id)
{
    std::vector<S2C_BonusInfo>::iterator it = std::find_if(m_shopData.m_bonusList.begin(), m_shopData.m_bonusList.end(), [&](const S2C_BonusInfo& i_info) { return i_info.objectId == coin_id; });
    if (it != m_shopData.m_bonusList.end())
        return (*it).quantity;
    return 0;
}

/////////////// Logic ///////////////

int CustomLevelShopMgr::getRefreshShopCost()
{
	return 0;
}

int CustomLevelShopMgr::getRefreshShopTimes()
{
	return 0;
}

void CustomLevelShopMgr::loadData(const CustomLevelShopData& shopData)
{
    m_shopData = shopData;
    PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
    profile->SetMaterialNum(id_mat_customlevel_play_coin, shopData.m_leftZMatchCoin);
    profile->SetMaterialNum(id_mat_customlevel_create_coin, shopData.m_leftCoinHard);
}

const CustomLevelShopData& CustomLevelShopMgr::getShopData() const
{
    return m_shopData;
}
