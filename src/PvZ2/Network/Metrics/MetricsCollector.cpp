//
//  MetricsCollector.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "MetricsCollector.h"
#include "DamageInfo.h"
#include "CollectableSun.h"
#include "CollectableCoin.h"
#include "CollectableKey.h"
#include "PlantTrialConfig.h"
#include "TalkingGame/talking_game.h"
#include "LogCollector/LogCollector.h"
#include "ProfileUtils.h"
#include "PlayerInfo.h"
#include "ActivityConfig.h"
#include "gameNetWork/NetworkData.h"
#include "NameMapper.h"
#include "GameStateMgr.h"
#include "LawnApp.h"
#include "Board.h"
#include "DinosaurDangerModule.h"
#include "DefineIDMgr.h"
#include "logServer/LogServer.h"
#include "SexyAppFramework/drivers/app/android/JavaInterface.h"

static std::map<std::string, int> gAdsShowTimes;

/////////////// Accessors ///////////////

std::string MetricsCollector::GetPCPID()
{
	return MetricsCollectorNameSpace::GetPCPID();
}

std::string MetricsCollector::GetPackageName()
{
	return Android::Util::GetPackageName();
}

void MetricsCollector::SetGameplayMetrics(const GameplayMetrics& i_metrics)
{
	m_gameplayMetrics = i_metrics;
}

/////////////// Lifecycle ///////////////

MetricsCollector::MetricsCollector() :
	m_HttpDriverForTest(FakeHttpDriver::GetInstance()),
	m_sessionNeedsReporting(false),
	m_rawSessionTime(0)
{
	resetGameData();
	m_ProductVersion = gSexyAppBase->mProductVersion;
	m_pvpBattleLogNumber = 0;
	m_enabled = true;
}

MetricsCollector::~MetricsCollector()
{
	gMessageRouter->Unsubscribe(this);
}

void MetricsCollector::Init()
{
	gSexyAppBase->mAppDriver->ApplicationDidEnterBackground.Connect(*this, &MetricsCollector::OnEnterBack);
	registerEventsWithLawnApp();
}

void MetricsCollector::Term()
{
	gMessageRouter->Unsubscribe(this);
	flushCashedEvents();
	Sexy::MetricsManager::DeleteSharedMetricsManager();
}

/////////////// Logic ///////////////
void MetricsCollector::onPlantfoodGrabbedWhenFull(CollectablePlantfood* i_plantfood)
{
	m_gameplayMetrics.PlantFoodGrabsWhenFull++;
}

void MetricsCollector::onYetiSpawned()
{
	m_gameplayMetrics.YetiSpawned++;
}

void MetricsCollector::AppendLogHead(const std::string& table)
{
	LogServer::Instance()->AppendMsg(table).AppendMsg(GetPCPID()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
}

void MetricsCollector::setGameID(const std::string& i_userID)
{
	m_startTime = Sexy::SexyTime();
	std::ostringstream stream;
	stream << i_userID << "_" << m_startTime;
	m_gameID = stream.str();
}

void MetricsCollector::resetSession()
{
	m_rawSessionTime = Sexy::SexyTime();
	std::ostringstream stream;
	stream << m_rawSessionTime;
	m_sessionID = stream.str();
	m_numberOfGamesPlayedThisSession = 0;
	m_sessionNeedsReporting = true;
}

void MetricsCollector::onOpenUI(const std::string& strUI)
{
	AppendLogHead("openui");
	LogServer::Instance()->AppendMsg(strUI);
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onGetReward(const std::string& strRewardType, const std::string& strRewardName)
{
	AppendLogHead("getreward");
	LogServer::Instance()->AppendMsg(strRewardType);
	LogServer::Instance()->AppendMsg(strRewardName);
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onAndroidSDKInit(int isEnd, int state)
{
	if (!isEnd)
		BehaviorLog::funnelStart("SDK_Init");
	else
		BehaviorLog::funnelEnd("SDK_Init", state == 0);
}

void MetricsCollector::onAndroidSDKLogin(int isEnd, int state)
{
	if (!isEnd)
		BehaviorLog::funnelStart("SDK_Login");
	else
		BehaviorLog::funnelEnd("SDK_Login", state == 0);
}

void MetricsCollector::ClearPlantMetricsUsedTimes()
{
	for (std::vector<PlantMetrics>::iterator it = m_plantMetrics.begin(); it != m_plantMetrics.end(); ++it)
		it->TimesFoodUsed = 0;
}

void MetricsCollector::onKeyClicked(Collectable* i_collectable)
{
	if (i_collectable && i_collectable->GetType() && i_collectable->GetType()->IsA<CollectableKeyType>())
		m_gameplayMetrics.KeysCollected++;
}

bool MetricsCollector::NeedPlantTrialLog(const std::string& level)
{
	if (ProfileUtils::TotalGamesPlayedForLevel(level) < 2)
	{
		BoardResult result = gLawnApp->m_board->GetBoardResult();
		if (result == BOARDRESULT_WON || result == BOARDRESULT_LOST)
		{
			const TrialLogData* logData = gLawnApp->GetPlantTrialConfig().GetLogDataByLevel(level);
			if (logData)
				return m_PlantedPlants.find(logData->strPlant) != m_PlantedPlants.end();
		}
	}

	return false;
}

void MetricsCollector::OnPinataParty(const std::string& activeLevelName)
{
	BehaviorLog::missionEvent("Pinataparty", activeLevelName, "", "");
}

void MetricsCollector::onSummerActivity(const std::string& activityName)
{
	BehaviorLog::event("Join", {activityName}, "");
}

void MetricsCollector::onTutorialFTUE(int event)
{
	Sexy::OutputDebugStrF("TutorialFTUE EventID : %d", event);
	AppendLogHead("tutorial_ftue");
	std::stringstream stream;
	stream << event;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::SendBattleResultWithDinosuarDanger(const std::vector<S2CBonusInfo>& materialInfo)
{
	DString bonus;
	for (std::vector<S2CBonusInfo>::const_iterator it = materialInfo.begin(), end = materialInfo.end(); it != end; ++it)
	{
		const S2CBonusInfo& item = *it;
		int objectId = item.objectId;
		int quantity = item.quantity;
		std::string name = MaterialItemMapper::GetInstance().GetNameForId(objectId);
		bonus.join({name, DString(quantity)}, ",");
	}
	KV kv;
	std::string result = kv.add(MetricsCollectorNameSpace::GetCoin(m_gameplayMetrics.CoinsCollected)).add(bonus).commit().c_str();
	SendBattleResultNew(result);
}

void MetricsCollector::onAdsOpen(const std::string& placement)
{
	if (gAdsShowTimes.find(placement) != gAdsShowTimes.end())
		BehaviorLog::inGameBehavior("AD", {"Show_Times", DString(gAdsShowTimes[placement]), "0", "0"}, "");
}

void MetricsCollector::onNationalDayConsumeDimondsInLottery(const std::string& itemName, int iCount)
{
	LogServer::Instance()->AppendMsg("nd_lottery").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << itemName;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << iCount;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onLoadingComplete()
{
	AppendLogHead("loading_finish");
	std::stringstream stream;
	std::string id = DefineIDMgr::GetInstance().GetNewUserDefineID();
	std::string result;
	for (int i = 0; i < id.size(); i += 4)
	{
		result.append(id, i, 4);
		result.append(1, ' ');
	}
	stream.str("");
	stream << result;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time(NULL) - gLawnApp->GetStartLoadingTime();
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::OnTGCraft(int i_type, const std::map<int, int>& i_rewardContent)
{
	std::vector<LogGameItemData> items;
	for (std::map<int, int>::const_iterator it = i_rewardContent.begin(), end = i_rewardContent.end(); it != end; ++it)
		items.push_back(LogGameItemData(it->first, it->second));
	std::string log = GetGameItemChangedLog(items);
	BehaviorLog::inGameBehavior("Item_Purchase", {"Plant_Crafting", DString(i_type).c_str()}, log.c_str());
}

void MetricsCollector::SendBattleResultVolcanoSnow(S2C_VacationLevelEndData* pVacationData)
{
	DString bonus;
	if (pVacationData != NULL)
	{
		int total = 0;
		for (std::vector<VacationMaterialItem>::iterator it = pVacationData->m_total.begin(), end = pVacationData->m_total.end(); it != end; ++it)
		{
			VacationMaterialItem item = *it;
			if (item.m_id == pVacationData->m_drop.m_id)
			{
				total = item.m_count;
				break;
			}
		}
		std::string name = MaterialItemMapper::GetInstance().GetNameForId(pVacationData->m_drop.m_id);
		bonus.join({name, DString(pVacationData->m_drop.m_count), DString(total), DString(total - pVacationData->m_drop.m_count)}, ",");
	}
	KV kv;
	std::string result = kv.add(MetricsCollectorNameSpace::GetCoin(m_gameplayMetrics.CoinsCollected)).add(bonus).commit().c_str();
	SendBattleResultNew(result);
}

void MetricsCollector::onLimitLotteryExchange(const std::vector<int>& params)
{
	if (params.size() == 4)
		BehaviorLog::inGameBehavior("Lucky_Wheel_Shop", {DString(params[0]), DString(params[1]), DString(params[2]), DString(params[3])}, "");
}

void MetricsCollector::OnGLLotteryReward(int i_type, int i_rechargeNum, const std::map<int, int>& i_rewardContent)
{
	std::vector<LogGameItemData> items;
	for (std::map<int, int>::const_iterator it = i_rewardContent.begin(), end = i_rewardContent.end(); it != end; ++it)
		items.push_back(LogGameItemData(it->first, it->second));
	std::string log = GetGameItemChangedLog(items);
	BehaviorLog::event("Spend_Gems_Reward", {DString(i_type).c_str(), DString(i_rechargeNum).c_str()}, log.c_str());
}

void MetricsCollector::onBattleSettlement(int points, int rank, const std::map<int, int>& i_rewardContent)
{
	std::stringstream stream;
	stream.str("");
	for (std::map<int, int>::const_iterator it = i_rewardContent.begin(), end = i_rewardContent.end(); it != end; ++it)
	{
		stream << it->first;
		stream << ",";
	}
	BehaviorLog::inGameBehavior("Battle_Settlement", {DString(points), DString(rank), stream.str()}, "");
}

void MetricsCollector::onCodeReward(const std::string& codeInfo, const std::string& channelId, const std::vector<S2CCodeRewardPlantNum>& rewardInfo)
{
	std::vector<LogGameItemData> items;
	for (std::vector<S2CCodeRewardPlantNum>::const_iterator it = rewardInfo.begin(), end = rewardInfo.end(); it != end; ++it)
	{
		const S2CCodeRewardPlantNum& reward = *it;
		items.push_back(LogGameItemData(reward.m_plantID, reward.m_num));
	}
	std::string log = GetGameItemChangedLog(items);
	BehaviorLog::inGameBehavior("Event", {"Gift_Exchange", DString(codeInfo), DString(channelId), "0"}, log);
}

void MetricsCollector::OnGetFreeGems(const std::string& typeId, const int getFreeGems)
{
	std::stringstream stream;
	stream << getFreeGems;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	LogServer::Instance()->AppendMsg("getfreegems_1").AppendMsg(GetPCPID()).AppendMsg(m_ProductVersion).AppendMsg(typeId).AppendMsg(MetricsCollectorNameSpace::GetCurrentWorld()).AppendMsg(stream.str());
	stream.str("");
	stream << profile->GetGiveGems();
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onCoinsuse(int cost, const std::string& objName)
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream << cost;
	LogServer::Instance()->AppendMsg("coinsuse_1").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion).AppendMsg(objName).AppendMsg(stream.str());
	stream.str("");
	stream << profile->GetNumCoins();
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
	talkingGame::GetInstancePtr()->useGold(objName.c_str(), cost);
}

void MetricsCollector::onRechargeForCukePackage(const MagentoProductPropsPtr& productPtr)
{
	MagentoProductProps* product = productPtr.operator->();
	RechargeInfo rechargeInfo;
	std::string channel = "unknown";
	const PaymentResultInfo& payment = gLawnApp->GetPaymentResultInfo();
	channel = payment.payType;
	rechargeInfo.platform = channel;
	rechargeInfo.SKU_ID = product->Sku;
	rechargeInfo.unit_price = DString(product->GetPriceInUSD()).c_str();
	rechargeInfo.pay_source = "unknown";
	rechargeInfo.paySN = payment.orderId;
	rechargeInfo.return_code = payment.resultCode;
	KV kv;
	DString item;
	std::string itemName = "PowerupTacticalCuke";
	int count = gLawnApp->GetActivityConfig()->GetCukePackageAddCount();
	item.join({DString(itemName), DString(count), DString(count), DString(0)}, ",");
	kv.add(item);
	std::string result = kv.commit().c_str();
	BehaviorLog::recharge(rechargeInfo, result);
}

void MetricsCollector::onGetDangerRoomLoot(int iWave, int iLevel, std::vector<PlantInfo>& plants)
{
	if (ProfileMgr::GetInstance().GetCurrentProfile() == NULL)
		return;
	AppendLogHead("dangerroomloot");
	std::stringstream stream;
	stream.str("");
	for (int i = 0; i < plants.size(); i++)
	{
		stream << plants[i].iPlantId;
		stream << " ";
		stream << plants[i].bAvatar;
		stream << ",";
	}
	LogServer::Instance()->AppendMsg(stream.str());
	std::string plantList = stream.str();
	stream.str("");
	stream << iLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << iWave;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onItemExchange(const MagentoProductPropsPtr& prpduct, int cost, int costtype)
{
	if (!(prpduct && (costtype == 0 || costtype == 1)))
		return;
	AppendLogHead("exchangeitem");
	std::stringstream stream;
	stream.str("");
	stream << prpduct->ObjectItem;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << prpduct->ObjectCount;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	if (cost < 0)
		cost = 0;
	stream << cost;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	if (costtype == 0)
		stream << "leaf";
	else if (costtype == 1)
		stream << "stone";
	LogServer::Instance()->AppendMsg(stream.str());
	std::string log = stream.str();
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onPlantUnlockStar(int needStarNum, const std::string& plantName)
{
	std::stringstream stream;
	stream << needStarNum;
	LogServer::Instance()->AppendMsg("plantunlockstar_1").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion).AppendMsg(plantName).AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
	std::string result = KV().add(MetricsCollectorNameSpace::GetPlant(plantName, 1, 1)).add(MetricsCollectorNameSpace::GetStar(-needStarNum)).commit().c_str();
	BehaviorLog::itemPurchase("Map", "PvE_Growth", result);
}

void MetricsCollector::LogItemPurChase3(const std::string& itemName, int gemCost, int freeGem)
{
	DString mission;
	DString worldName(m_wldName);
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile == NULL)
		return;
	mission = profile->GetCurrentLevel();
	if (worldName == "activity")
		mission = MetricsCollectorNameSpace::GetActivityMissionName(mission.c_str());
	else
		mission = MetricsCollectorNameSpace::GetMissionName(mission.c_str());
	DString item;
	item = itemName;
	if (gLawnApp->m_board != NULL && gLawnApp->m_board->IsDangerRoom())
		item = "Endless_" + item;
	std::vector<LogGameItemData> items;
	LogGameItemData gem(NameMapperBase::GemServerID, gemCost);
	gem.m_freeNum = freeGem;
	items.push_back(gem);
	std::string log = gLawnApp->GetMetricsCollector()->GetGameItemChangedLog(items);
	BehaviorLog::missionPurchaseEx("PvE_Mission", mission, item, log);
}

void MetricsCollector::onDangerRoomFinish(std::vector<PlantInfo>& plants, int iLevel, int iScore)
{
	if (ProfileMgr::GetInstance().GetCurrentProfile() == NULL)
		return;
	AppendLogHead("dangerroomfinish");
	std::stringstream stream;
	stream.str("");
	for (int i = 0; i < plants.size(); i++)
	{
		stream << plants[i].iPlantId;
		stream << " ";
		stream << plants[i].iLv;
		stream << " ";
		stream << plants[i].bAvatar;
		stream << ",";
	}
	LogServer::Instance()->AppendMsg(stream.str());
	std::string plantList = stream.str();
	stream.str("");
	stream << iLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << iScore;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onLimitLotteryDraw(const std::vector<int>& params, const std::vector<int>& props)
{
	if (params.size() != 3)
		return;
	std::stringstream stream;
	stream.str("");
	for (std::vector<int>::const_iterator it = props.begin(), end = props.end(); it != end; ++it)
	{
		stream << *it;
		stream << ",";
	}
	BehaviorLog::inGameBehavior("Lucky_Wheel", {DString(params[0]), stream.str(), DString(params[1]), DString(params[2])}, "");
}

void MetricsCollector::OnFake(int fakCode)
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream << fakCode;
	LogServer::Instance()->AppendMsg("fake_1").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion).AppendMsg(stream.str());
	stream.str("");
	stream << profile->GetRechargeGems();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << profile->GetGiveGems();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << profile->GetNumCoins();
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
}

KV GetKVFromInfo(const LogPurchaseInfo& i_info)
{
	KV kv;
	if (i_info.costKind == "gem")
		kv.add(MetricsCollectorNameSpace::GetUsePaidGem(i_info.cost - i_info.freeGemsCost)).add(MetricsCollectorNameSpace::GetUseFreeGem(i_info.freeGemsCost));
	else if (i_info.costKind == "coin")
		kv.add(MetricsCollectorNameSpace::GetUseCoin(i_info.cost));
	else if (i_info.costKind == "star")
		kv.add(MetricsCollectorNameSpace::GetUseStar(i_info.cost));

	for (std::vector<LogItemInfo>::const_iterator it = i_info.itemInfos.begin(), end = i_info.itemInfos.end(); it != end; ++it)
	{
		const LogItemInfo& item = *it;
		if (item.type == "gem")
			kv.add(MetricsCollectorNameSpace::GetPaidGem(item.num));
		else if (item.type == "coin")
			kv.add(MetricsCollectorNameSpace::GetCoin(item.num));
		else if (item.type == "plant_piece")
			kv.add(MetricsCollectorNameSpace::GetPlantPiece(item.itemName, item.num));
		else if (item.type == "avatar_piece")
			kv.add(MetricsCollectorNameSpace::GetAvatarPiece(item.itemName, item.num));
		else if (item.type == "acessory_piece")
			kv.add(MetricsCollectorNameSpace::GetAccessoryPiece(item.itemName, item.num));
		else if (item.type == "plant")
			kv.add(MetricsCollectorNameSpace::GetPlant(item.itemName, item.lv, item.num));
		else if (item.type == "avatar")
			kv.add(MetricsCollectorNameSpace::GetAvatar(item.itemName, item.num));
		else if (item.type == "acessory")
			kv.add(MetricsCollectorNameSpace::GetAccessory(item.itemName, item.num));
	}
	return kv;
}

void MetricsCollector::onRecharge(const std::string& sku, const int getGemsCount, const int costPrice)
{
	RechargeInfo rechargeInfo;
	std::string channel = "unknown";
	const PaymentResultInfo& payment = gLawnApp->GetPaymentResultInfo();
	channel = payment.payType;
	rechargeInfo.platform = channel;
	rechargeInfo.SKU_ID = sku;
	rechargeInfo.unit_price = DString(costPrice).c_str();
	rechargeInfo.pay_source = "unknown";
	rechargeInfo.paySN = payment.orderId;
	rechargeInfo.return_code = payment.resultCode;
	std::string result = KV().add(MetricsCollectorNameSpace::GetPaidGem(getGemsCount)).commit().c_str();
	BehaviorLog::recharge(rechargeInfo, result);
}

void MetricsCollector::onItemPurchaseInfo(const LogPurchaseInfo& info)
{
	KV kv = GetKVFromInfo(info);
	std::string result = kv.commit().c_str();
	BehaviorLog::itemPurchase(info.locationKind, info.location, result);
	if (gGameStateMgr->GetState() == GAME_Game)
	{
		PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
		if (profile != NULL)
		{
			std::string level = profile->GetCurrentLevel();
			std::string items = "";
			for (int i = 0; i < info.itemInfos.size(); i++)
			{
				std::string itemName = info.itemInfos[i].itemName;
				items += itemName;
				if (i < info.itemInfos.size() - 1)
					items += ",";
			}
			BehaviorLog::missionPay(level, items, result);
		}
	}
}

void MetricsCollector::onWorldMapUnLock(int gems, const std::string& worldName, int costFreeGems)
{
	KV kv;
	if (gems > 0)
	{
		if (costFreeGems > 0)
			kv.add(MetricsCollectorNameSpace::GetUsePaidGem(gems - costFreeGems)).add(MetricsCollectorNameSpace::GetUseFreeGem(costFreeGems));
		else
			kv.add(MetricsCollectorNameSpace::GetUsePaidGem(gems));
	}
	std::string result = kv.commit();
	BehaviorLog::itemPurchase("Map", worldName, result);
	BehaviorLog::inGameBehavior("Unlock_World", {worldName}, result);
}

void MetricsCollector::onPlantLevelUpOK(const std::string& type, int level)
{
	std::string result = KV().add(MetricsCollectorNameSpace::GetPlant(type, level - 1, -1)).add(MetricsCollectorNameSpace::GetPlant(type, level, 1)).commit().c_str();
	BehaviorLog::inGameBehavior("Plant_Upgrade", std::vector<std::string>(), result);
}

void MetricsCollector::onRechargeLog(const MagentoProductPropsPtr& info)
{
	RechargeInfo rechargeInfo;
	std::string channel = "unknown";
	const PaymentResultInfo& payment = gLawnApp->GetPaymentResultInfo();
	channel = payment.payType;
	rechargeInfo.platform = channel;
	rechargeInfo.SKU_ID = info->Sku;
	rechargeInfo.unit_price = DString(info->GetPriceInUSD()).c_str();
	rechargeInfo.pay_source = "unknown";
	rechargeInfo.paySN = payment.orderId;
	rechargeInfo.return_code = payment.resultCode;
	LogPurchaseInfo purchaseInfo;
	if (GetInfoFromMagento(purchaseInfo, info, "Map|Store", 0))
	{
		KV kv = GetKVFromInfo(purchaseInfo);
		std::string result = kv.commit().c_str();
		BehaviorLog::recharge(rechargeInfo, result);
	}
}

void MetricsCollector::onItemPurchaseInfo2(const MagentoProductPropsPtr& product, const std::string& location, int costFreeGems)
{
	LogPurchaseInfo info;
	if (GetInfoFromMagento(info, product, location, costFreeGems))
		onItemPurchaseInfo(info);

	SendVocationBossPurchaseLog(product);
}

void MetricsCollector::onPowerupEquipped(const std::string& i_powerupName)
{
	if (i_powerupName == "powerupwizardfinger")
		m_gameplayMetrics.WizardFingerPowerupUses = 0;
	else if (i_powerupName == "powerupflickzombie")
		m_gameplayMetrics.FlickPowerupUses = 0;
	else if (i_powerupName == "poweruppinchzombie")
		m_gameplayMetrics.PinchPowerupUses = 0;
	else if (i_powerupName == "poweruptacticalcuke")
		m_gameplayMetrics.TacticalCukePowerupUses = 0;
	else if (i_powerupName == "powerupvasebreakerreveal")
		m_gameplayMetrics.RevealVasePowerupUses = 0;
	else if (i_powerupName == "powerupvasebreakerbutter")
		m_gameplayMetrics.ButterZombiePowerupUses = 0;
	else if (i_powerupName == "powerupvasebreakermove")
		m_gameplayMetrics.MoveVasePowerupUses = 0;
}

void MetricsCollector::onWechatShare()
{
	LogServer::Instance()->AppendMsg("wechat_share").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onChooseUpdateResult(int i_type)
{
	AppendLogHead("update_choose_result");
	std::stringstream stream;
	stream.str("");
	stream << i_type;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onDownloadUpdateVersion(int i_type)
{
	AppendLogHead("update_download");
	std::stringstream stream;
	stream.str("");
	stream << i_type;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onInstallUpdateVersion(int i_type)
{
	AppendLogHead("update_install");
	std::stringstream stream;
	stream.str("");
	stream << i_type;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onGemCompensation(int gems)
{
	AppendLogHead("gem_compensation");
	std::stringstream stream;
	stream.str("");
	stream << gems;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onGemsCostReward(int step)
{
	AppendLogHead("gemscost_reward");
	std::stringstream stream;
	stream.str("");
	stream << step;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onLanternReward(int Level)
{
	AppendLogHead("lantern_reward");
	std::stringstream stream;
	stream.str("");
	stream << Level;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onOldUserBackReward(int i_rewardtype)
{
	AppendLogHead("olduserback_rd");
	std::stringstream stream;
	stream.str("");
	stream << i_rewardtype;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onRedPackOpen(int i_openNum)
{
	AppendLogHead("red_pack_open");
	std::stringstream stream;
	stream.str("");
	stream << i_openNum;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onRiddlesCorrectPercent(int i_percent)
{
	AppendLogHead("riddles_correct_percent");
	std::stringstream stream;
	stream.str("");
	stream << i_percent;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onDangerRoomAwardGet(int iLevel)
{
	AppendLogHead("dangerroomawardget");
	std::stringstream stream;
	stream.str("");
	stream << iLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onDangerRoomReward(int i_itemId)
{
	AppendLogHead("dangerroom_rd");
	std::stringstream stream;
	stream.str("");
	stream << i_itemId;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onChargeReward(const std::string& str_item)
{
	AppendLogHead("charge_reward");
	std::stringstream stream;
	stream.str("");
	stream << str_item;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onBlackPackageCharge(const std::string& sku)
{
	BehaviorLog::inGameBehavior("BR", {"1", sku}, "");
}

void MetricsCollector::OnTGTutorial(int i_step)
{
	BehaviorLog::inGameBehavior("Tutorial_Crafting", {DString(i_step).c_str()}, "");
}

void MetricsCollector::onSpecificGoodsObtain(const std::string& i_objectName, int i_num)
{
	AppendLogHead("specific_goods_obtain");
	LogServer::Instance()->AppendMsg(i_objectName);
	std::stringstream stream;
	stream.str("");
	stream << i_num;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onTutori(int i_type, int i_state)
{
	std::string behaviorID;
	switch (i_type)
	{
	case 0:
		behaviorID = "Tutorial_PvE";
		break;
	case 1:
		behaviorID = "Tutorial_PvP";
		break;
	default:
		return;
	}

	BehaviorLog::inGameBehavior(behaviorID, {DString(i_state).c_str()}, "");
}

void MetricsCollector::onTutoriGuidIgnore(int ignore)
{
	std::stringstream stream;
	stream << ignore;
	LogServer::Instance()->AppendMsg("guide_1").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion).AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onBattleVictory(int winStreak, int rewardId)
{
	BehaviorLog::inGameBehavior("Battle_Victory", {DString(winStreak), DString(rewardId)}, "");
}

void MetricsCollector::onBattleShop(int coinCount, int propId)
{
	BehaviorLog::inGameBehavior("Battle_Shop", {DString(coinCount), DString(propId)}, "");
}

void MetricsCollector::onLimitLotteryBuyCoin(int yuan, int coin)
{
	BehaviorLog::inGameBehavior("Lucky_Wheel_Coin", {DString(yuan), DString(coin)}, "");
}

void MetricsCollector::onDLCRecord(int type)
{
	std::stringstream stream;
	stream << type;
	LogServer::Instance()->AppendMsg("dlc_process").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::OnMissionUnlock(const std::string& missioName)
{
	LogServer::Instance()->AppendMsg("missionunlock_1").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion).AppendMsg(missioName);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	talkingGame::GetInstancePtr()->setLevel(ProfileUtils::CompletedLevelCount());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onPlantLevelUp(const std::string& type, int level)
{
	AppendLogHead("plant_levelup");
	std::stringstream stream;
	stream.str("");
	stream << type;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << level;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onBattleBuyTimes(const std::string& buyPatterns, int num, int propId)
{
	BehaviorLog::inGameBehavior("Battle_Buy_Times", {buyPatterns, DString(num), DString(propId)}, "");
}

void MetricsCollector::onRechargeBundleLog(const std::string& logType, int bundleId, const std::string& pushType)
{
	BehaviorLog::event("Bundle_Event", {logType, DString(bundleId).c_str(), pushType}, "");
}

void MetricsCollector::onCheckUpdateClick()
{
	AppendLogHead("check_update_click");
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onGetUpdateReward()
{
	AppendLogHead("get_update_reward");
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onIfengfengClick()
{
	AppendLogHead("ifengfeng_click");
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onInvalidAccount()
{
	AppendLogHead("invalid_account");
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onRiddlesParticipate()
{
	AppendLogHead("riddles_participate");
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onTmallClick()
{
	AppendLogHead("tmall_click");
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onCoinSpawned(CollectableCoin* i_coin)
{
	if (i_coin && i_coin->IsA<CollectableCoin>())
		m_gameplayMetrics.CoinsSpawned += i_coin->CastChecked<CollectableSun>()->GetSunValue();
}

void MetricsCollector::onCoinClicked(Collectable* i_collectable)
{
	if (i_collectable && i_collectable->IsA<CollectableCoin>())
		m_gameplayMetrics.CoinsCollected += i_collectable->CastChecked<CollectableSun>()->GetSunValue();
}


void MetricsCollector::flushCashedEvents()
{
}

void MetricsCollector::setMetricsManager()
{
}

void MetricsCollector::onSNSFlow()
{
}

void MetricsCollector::onSunProducedByShovel(int i_amount)
{
	m_gameplayMetrics.SunSpent += i_amount;
	m_gameplayMetrics.SunShoveUsedCount++;
}

void MetricsCollector::onRechargeLogWithSalesUiReward(const MagentoProductPropsPtr& product)
{
	m_tempMagento = *product.Get();
}

void MetricsCollector::onPlantDamageTaken(Plant* i_plant, Damage_Info& i_damageRemaining)
{
	m_gameplayMetrics.TotalPlantDamage = m_gameplayMetrics.TotalPlantDamage + i_damageRemaining.Amount;
}

void MetricsCollector::onCurrencyPlantfoodPurchased(int i_amont)
{
}

void MetricsCollector::onFestivalEntrance(int mode, int level, const std::string& itemName)
{
}

void MetricsCollector::onGateUnLock(const MapEventItem* event, const std::string& worldName, int costFreeGems)
{
}

void MetricsCollector::onKeyGatePurchased(const MapEventItem* i_gate)
{
}

void MetricsCollector::onLineUnlock(const MapEventItem* interactingEvent, std::string& worldName, int costFreeGems)
{
}

void MetricsCollector::onNewAccountRegister()
{
	BehaviorLog::gameRegister();
}

void MetricsCollector::onPlayerStarFlow(int i_newAmount)
{
}

void MetricsCollector::onRealGameStart()
{
	BehaviorLog::gameStart();
}

void MetricsCollector::onStarGatePurchased(const MapEventItem* i_gate)
{
}

void MetricsCollector::onStorePurchase(MagentoProductProps* i_props)
{
}

void MetricsCollector::onWorldmapLoaded()
{
	onSessionStart();
}

void MetricsCollector::onMowerTriggered(LawnMower* i_mower)
{
	m_gameplayMetrics.MowersTriggered++;
}

void MetricsCollector::onNewWaveStarted(const WaveDefinition* i_wave)
{
	m_gameplayMetrics.WavesGenerated++;
}

void MetricsCollector::onWaveStarted(int i_wave, WaveType::WaveType i_type, bool i_isFinal)
{
	m_gameplayMetrics.WavesGenerated++;
}

void MetricsCollector::onPlantDied(Plant* i_plant)
{
	m_gameplayMetrics.PlantsLost++;
}

void MetricsCollector::onPlantPlanted(Plant* i_plant)
{
	if (i_plant)
	{
		m_gameplayMetrics.PlantsPlanted++;
		PlantMetrics& metrics = GetOrCreatePlantMetrics(i_plant->GetType()->TypeName);
		metrics.UseCount++;
		std::map<std::string, int>::iterator it = m_PlantedPlants.find(i_plant->GetType()->TypeName);
		if (it == m_PlantedPlants.end())
			m_PlantedPlants[i_plant->GetType()->TypeName] = 1;
		else
			m_PlantedPlants[i_plant->GetType()->TypeName]++;
	}
}

void MetricsCollector::onPlantfoodGrabbed(CollectablePlantfood* i_plantfood)
{
	m_gameplayMetrics.PlantFoodCollected++;
}

void MetricsCollector::onSunSpent(int i_amount)
{
	m_gameplayMetrics.SunSpent += i_amount;
}

void MetricsCollector::onYetiDefeated()
{
	m_gameplayMetrics.YetiDefeated++;
}

void MetricsCollector::onGetGachaUseGems(int paidGems, int freeGems)
{
	m_gachaUseFreeGems = freeGems;
	m_gachaUsePaidGems = paidGems;
}

void MetricsCollector::onAddPlantSalesUiReward(const PlantSalesUiReward& i_reward)
{
	m_plantSalesRewards.push_back(i_reward);
}

void MetricsCollector::ResetPvpBattleLogNumber()
{
	m_pvpBattleLogNumber = 0;
}

const GameplayMetrics& MetricsCollector::GetGameplayMetrics() const
{
	return m_gameplayMetrics;
}

void MetricsCollector::onSunSpawned(CollectableSun* i_sun)
{
	m_gameplayMetrics.SunSpawned += i_sun->GetSunValue();
}

void MetricsCollector::onSunClicked(CollectableSun* i_sun, SunCurrency i_upcomingAmount)
{
	m_gameplayMetrics.SunCollected += i_sun->GetSunValue();
}

void MetricsCollector::onSessionStart()
{
	if (m_enabled && m_sessionNeedsReporting)
	{
		m_sessionNeedsReporting = false;
		ProfileUtils::Profile()->IncrementSessionCount();
	}
}

void MetricsCollector::resetGameData()
{
	m_startTime = 0;
	m_gameID = "";
}

void MetricsCollector::onGameLoadStart()
{
	BehaviorLog::funnelStart("Gameload");
}

void MetricsCollector::onGameLoadEnd(const std::string& i_loadTime)
{
	BehaviorLog::funnelEnd("Gameload");
}

void MetricsCollector::onLevelStart()
{
	setGameID(GetPCPID());
	m_gameplayMetrics.GameStartTime = PVZ_T();
}

void MetricsCollector::onLevelEnd()
{
	if (m_enabled)
	{
		m_numberOfGamesPlayedThisSession++;
		SendBattleResult("missionfinish_6");
		if (!DinosaurDangerModule::IsInDinosaurDangerBattle() || gLawnApp->m_board->GetBoardResult() != BOARDRESULT_WON)
			SendBattleResultNew("");
		gLawnApp->m_board->ClearNewerPresentCollectCount();
		m_gameplayMetrics = GameplayMetrics();
		m_PlantedPlants.clear();
		ClearPlantMetricsUsedTimes();
	}
}

void MetricsCollector::onDangerRoomWaveStart(int iWave, int iLevel)
{
	AppendLogHead("dangerroomwavestart");
	std::stringstream stream;
	stream.str("");
	stream << iLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << iWave;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onDangerRoomWaveFinish(int iWave, int iLevel)
{
	AppendLogHead("dangerroomwavefinish");
	std::stringstream stream;
	stream.str("");
	stream << iLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << iWave;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpLogin(time_t time)
{
	AppendLogHead("PvpLogLogin");
	ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream.str("");
	stream << NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpGuideComplete(int step)
{
	AppendLogHead("PvpGuideComplete");
	ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream.str("");
	stream << NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << step;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpNetError(time_t time)
{
	AppendLogHead("PvpNetError");
	ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream.str("");
	stream << NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpRefreshStore(int cost)
{
	AppendLogHead("PvpRefreshStore");
	ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream.str("");
	stream << NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << cost;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpBuyItem(int id, int medalCount)
{
	AppendLogHead("PvpBuyItem");
	ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream.str("");
	stream << NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << id;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << medalCount;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpLoadTime(const std::string& device, time_t time)
{
	AppendLogHead("PvpLogLoadTime");
	ProfileMgr::GetInstance().GetCurrentProfile();
	std::stringstream stream;
	stream.str("");
	stream << NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId();
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(device);
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpBrainDie(const std::string& battleID, int row, time_t time)
{
	AppendLogHead("PvpLogBrainDie");
	LogServer::Instance()->AppendMsg(battleID);
	std::stringstream stream;
	stream.str("");
	stream << ++m_pvpBattleLogNumber;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << row;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpRecycleZombie(const std::string& battleID, const std::string& zombie, int level, time_t time)
{
	AppendLogHead("PvpLogRecycleZombie");
	LogServer::Instance()->AppendMsg(battleID);
	std::stringstream stream;
	stream.str("");
	stream << ++m_pvpBattleLogNumber;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(zombie.c_str());
	stream.str("");
	stream << level;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpZombiePlace(const std::string& battleID, const std::string& zombie, int level, int row, time_t time)
{
	AppendLogHead("PvpLogZombiePlace");
	LogServer::Instance()->AppendMsg(battleID);
	std::stringstream stream;
	stream.str("");
	stream << ++m_pvpBattleLogNumber;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(zombie.c_str());
	stream.str("");
	stream << level;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << row;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpPlantfoodZombie(const std::string& battleID, const std::string& zombie, int level, bool killed, time_t killTime)
{
	AppendLogHead("PvpLogPlantfoodZombie");
	LogServer::Instance()->AppendMsg(battleID);
	std::stringstream stream;
	stream.str("");
	stream << ++m_pvpBattleLogNumber;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(zombie.c_str());
	stream.str("");
	stream << level;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << killed;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << true;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::LogPvpSkillUse(const std::string& battleID, const std::string& skillName, int skillLevel, const Sexy::Point& pos, time_t time)
{
	AppendLogHead("PvpLogSkillUse");
	LogServer::Instance()->AppendMsg(battleID);
	std::stringstream stream;
	stream.str("");
	stream << ++m_pvpBattleLogNumber;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(skillName.c_str());
	stream.str("");
	stream << skillLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << pos.mX;
	stream << ",";
	stream << pos.mY;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << time;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onWishItem(const std::string& itemName)
{
	AppendLogHead("wishitem");
	LogServer::Instance()->AppendMsg(itemName);
	LogServer::Instance()->SendMsg();
	BehaviorLog::event("Daily_Boss", {"Plant_Desire", itemName}, "");
}

void MetricsCollector::OnJump(int i_fromId, int i_targetId)
{
	BehaviorLog::event("Jump", {DString(i_fromId).c_str(), DString(i_targetId).c_str()}, "");
}

void MetricsCollector::onNationalDayStoneLottery(int propid, int count)
{
	std::stringstream stream;
	stream.str("");
	stream << propid;
	stream << ":";
	stream << count;
	BehaviorLog::event("2019_SUMMER", {"USE_DIAMOND_LOTTERY_DRAW"}, stream.str());
}

void MetricsCollector::onStartNewVersionGame()
{
	AppendLogHead("game_start");
	std::stringstream stream;
	std::string id = DefineIDMgr::GetInstance().GetNewUserDefineID();
	std::string result;
	for (int i = 0; i < id.size(); i += 4)
	{
		result.append(id, i, 4);
		result.append(1, ' ');
	}
	stream.str("");
	stream << result;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onDailyAccessoryBonusFinish(int i_costtype)
{
	LogServer::Instance()->AppendMsg("DailyAccessoryBonus").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << i_costtype;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onBirthdayZFinish(bool isWin)
{
	LogServer::Instance()->AppendMsg("birthdayz_win_or_loss").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << isWin;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onBirthdayZReward(int i_rewardtype)
{
	LogServer::Instance()->AppendMsg("birthdayz_rd").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << i_rewardtype;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::OnLoginReward(int i_loginId)
{
	std::stringstream stream;
	LogServer::Instance()->AppendMsg("loginreward").AppendMsg(GetPCPID()).AppendMsg(m_ProductVersion);
	stream.str("");
	stream << i_loginId;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::OnEnterBack()
{
	unsigned long seconds = (Sexy::SexyTime() - m_rawSessionTime) / 1000;
	if (seconds == 0)
		return;
	std::stringstream stream;
	stream << seconds;
	LogServer::Instance()->AppendMsg("userlogout_1").AppendMsg(GetPCPID()).AppendMsg(m_ProductVersion).AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	LogServer::Instance()->SendMsg();
	Sexy::SexySleep(10);
}

void MetricsCollector::onFiveYearsCosmobonus(const std::vector<int>& rewardId)
{
	std::stringstream stream;
	stream.str("");
	for (std::vector<int>::const_iterator it = rewardId.begin(); it != rewardId.end(); ++it)
	{
		stream << *it;
		stream << ",";
	}
	BehaviorLog::event("FiveYears_Cosmobonus", {stream.str()}, "");
}

void MetricsCollector::onBuyTimeMetrics(std::vector<LogCacheInfo>& i_info)
{
	AppendLogHead("buytime_metrics");
	std::stringstream stream;
	stream.str("");
	for (int i = 0; i < i_info.size(); i++)
	{
		stream << i_info[i].time;
		stream << " ";
		stream << i_info[i].buytime;
		stream << ",";
	}
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onNationalDayDailyReward(int day, const std::vector<int>& rewardId)
{
	std::stringstream stream;
	stream.str("");
	for (std::vector<int>::const_iterator it = rewardId.begin(), end = rewardId.end(); it != end; ++it)
	{
		stream << *it;
		stream << ",";
	}
	BehaviorLog::event("National_Day_Prize", {DString(day), stream.str()}, "");
}

void MetricsCollector::onFiveYearsExchange(const std::map<int, int>& exchangeNeed, int id)
{
	std::stringstream stream;
	stream.str("");
	for (std::map<int, int>::const_iterator it = exchangeNeed.begin(); it != exchangeNeed.end(); ++it)
	{
		stream << it->first;
		stream << ",";
	}
	BehaviorLog::event("FiveYears_Exchange", {stream.str(), DString(id)}, "");
}

void MetricsCollector::onPlantfoodSpawned(CollectablePlantfood* i_plantfood)
{
	m_gameplayMetrics.PlantFoodSpawned++;
	Board* board = gLawnApp->m_board;
	if (board->GetPlantfoodMax() == board->GetPlantfoodCount())
		m_gameplayMetrics.PlantFoodSpawnedWhenFull++;
}

std::string MetricsCollector::GetProductVersion()
{
	return m_ProductVersion;
}

void MetricsCollector::onCheckBossFightRate(bool isWin)
{
	AppendLogHead("bossfight_win_or_loss");
	std::stringstream stream;
	stream.str("");
	stream << MetricsCollectorNameSpace::GetCurrentWorld();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << MetricsCollectorNameSpace::GetCurrentLevel();
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << isWin;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onRedPacketRewardGot(int i_type, int i_Num, const std::map<int, int>& i_rewardContent)
{
	std::vector<LogGameItemData> items;
	for (std::map<int, int>::const_iterator it = i_rewardContent.begin(), end = i_rewardContent.end(); it != end; ++it)
		items.push_back(LogGameItemData(it->first, it->second));
	std::string log = GetGameItemChangedLog(items);
	BehaviorLog::inGameBehavior("Item_Purchase", {"HB_Gacha", DString(i_Num), DString(i_type)}, log);
}

void MetricsCollector::onRechargeRewardGot(int i_type, int i_rechargeNum, const std::map<int, int>& i_rewardContent)
{
	std::vector<LogGameItemData> items;
	for (std::map<int, int>::const_iterator it = i_rewardContent.begin(), end = i_rewardContent.end(); it != end; ++it)
		items.push_back(LogGameItemData(it->first, it->second));
	std::string log = GetGameItemChangedLog(items);
	BehaviorLog::event("First_Recharge_Event", {DString(i_type).c_str(), DString(i_rechargeNum).c_str()}, log);
}

void MetricsCollector::onPlantTrialBuy(int iType, const std::string& strSku)
{
	std::stringstream stream;
	LogServer* server = LogServer::Instance();
	MagentoProductPropsPtr product = Magento::GetProductPtr(strSku);
	if (!product.IsValid())
		return;
	AppendLogHead("planttrial");
	stream.str("");
	stream << iType;
	server->AppendMsg(stream.str());
	stream.str("");
	stream << product->GetPriceInUSD(false);
	server->AppendMsg(stream.str());
	server->AppendMsg(strSku);
	server->SendMsg();
}

void MetricsCollector::onCharge10Reward(int i_plantId, int i_plantLv)
{
	LogServer::Instance()->AppendMsg("charge10reward").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << i_plantId;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_plantLv;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onActiveNewYearFinish(int i_type, const std::string& i_rewardcontent)
{
	LogServer::Instance()->AppendMsg("ActiveNewYear").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << i_type;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_rewardcontent;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onActiveProtectFinish(int i_plantId, int i_plantLv)
{
	LogServer::Instance()->AppendMsg("ActiveProtect").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << i_plantId;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_plantLv;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onAdsReward(const std::string& placement, const std::vector<S2CBonusInfo>& rewards)
{
	if (gAdsShowTimes.find(placement) != gAdsShowTimes.end())
	{
		std::vector<LogGameItemData> items;
		for (std::vector<S2CBonusInfo>::const_iterator it = rewards.begin(), end = rewards.end(); it != end; ++it)
			items.push_back(LogGameItemData((*it).objectId, (*it).quantity));
		std::string log = GetGameItemChangedLog(items);
		BehaviorLog::inGameBehavior("AD", {"AD_Reward", DString(gAdsShowTimes[placement]), "0", "0"}, log);
	}
}

void MetricsCollector::onDoubleFestivalRechargeReward(int level, const std::vector<int>& i_reward, const std::vector<int>& i_before)
{
	std::stringstream rewardStream;
	std::stringstream beforeStream;
	rewardStream.str("");
	beforeStream.str("");
	for (int i = 0; i < i_reward.size(); ++i)
	{
		rewardStream << i_reward[i];
		rewardStream << ",";
	}
	for (int i = 0; i < i_before.size(); ++i)
	{
		beforeStream << i_before[i];
		if (i % 2 == 0)
			beforeStream << ",";
		else
			beforeStream << ";";
	}
	BehaviorLog::inGameBehavior("2018_WINTER", {"Recharge", DString(level), rewardStream.str()}, beforeStream.str());
}

void MetricsCollector::onMissionDiamondUse(int levelId, const std::map<int, int>& propContent)
{
	std::stringstream stream;
	stream.str("");
	if (propContent.empty())
	{
		BehaviorLog::event("Mission_Diamond_Use", {DString(levelId)}, "");
		return;
	}
	std::map<int, int>::const_iterator it = propContent.begin();
		stream << it->first;
		stream << ",";
		stream << it->second;
		for (++it; it != propContent.end(); ++it)
		{
			stream << ";";
			stream << it->first;
			stream << ",";
			stream << it->second;
		}
		BehaviorLog::event("Mission_Diamond_Use", {DString(levelId)}, stream.str());
}

void MetricsCollector::onDailyAchievement(int i_actId, int i_targetNum)
{
	AppendLogHead("daily_achi");
	std::stringstream stream;
	stream.str("");
	stream << i_actId;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_targetNum;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
	DString actId(i_actId);
	DString targetNum(i_targetNum);
	BehaviorLog::event("Daily_Quest", {actId.c_str(), targetNum.c_str()}, "");
}

void MetricsCollector::onGameLogin(bool i_success)
{
	LogServer::Instance()->AppendMsg("game_login").AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	std::string first;
	std::string second;
	std::string id = first + "-" + second;
	stream.str("");
	stream << id;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << (int)i_success;
	LogServer::Instance()->AppendMsg(stream.str());
	std::string sessionId = gLawnApp->GetSessionId();
	stream.str("");
	stream << sessionId;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
	if (i_success)
		BehaviorLog::funnel("Login");
	else
		BehaviorLog::funnel("Login_Failed");
}

static int gRushthroughLevel;
static int gRushthroughTime;
static int gRushthroughPass;

void MetricsCollector::onFiveYearsRushthrough(const std::vector<int>& params)
{
	if (params.size() == 4)
	{
		BehaviorLog::event("FiveYears_Rushthrough", {DString(params[0]), DString(params[1]), DString(params[2])}, DString(params[3]));
	}
	else if (params.size() == 3)
	{
		gRushthroughLevel = params[0];
		gRushthroughTime = params[1];
		gRushthroughPass = params[2];
	}
	else if (params.size() == 1)
	{
		BehaviorLog::event("FiveYears_Rushthrough", {DString(gRushthroughLevel), DString(gRushthroughTime), DString(gRushthroughPass)}, DString(params[0]));
	}
}

void MetricsCollector::onLaunchCuke(bool success, int i_gemCost, int freeGem)
{
	m_tacticalCukeUsed = success;
	if (!success)
		return;
	if (i_gemCost == 0)
	{
		DString levelName;
		DString wldName(m_wldName);
		PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
		if (profile == NULL)
			return;
		levelName = profile->GetCurrentLevel();
		if (wldName == "activity")
			levelName = MetricsCollectorNameSpace::GetActivityMissionName(levelName.c_str());
		else
			levelName = MetricsCollectorNameSpace::GetMissionName(levelName.c_str());
		DString freeCuke = MetricsCollectorNameSpace::GetUseFreeCuke(-1);
		DString cukeName("FreeCuke");
		if (gLawnApp->m_board != NULL && gLawnApp->m_board->IsDangerRoom())
			cukeName = "Endless_" + cukeName;
		std::string result = KV().add(freeCuke).commit().c_str();
		BehaviorLog::missionPurchaseEx("PvE_Mission", levelName, cukeName, result);
	}
	else
	{
		DString cukeName("PaidCuke");
		LogItemPurChase3("PaidCuke", i_gemCost, freeGem);
	}
}

void MetricsCollector::onDoubleFestivalDailyReward(int i_day, const std::vector<int>& i_reward, std::vector<int>& i_before)
{
	std::stringstream rewardStream;
	std::stringstream beforeStream;
	rewardStream.str("");
	beforeStream.str("");
	for (int i = 0; i < i_reward.size(); ++i)
	{
		rewardStream << i_reward[i];
		if (i % 2 == 0)
			rewardStream << ",";
		else
			rewardStream << ";";
	}
	for (int i = 0; i < i_before.size(); ++i)
	{
		beforeStream << i_before[i];
		if (i % 2 == 0)
			beforeStream << ",";
		else
			beforeStream << ";";
	}
	BehaviorLog::inGameBehavior("2018_WINTER", {"LOGIN_REWARD", DString(i_day), rewardStream.str()}, beforeStream.str());
}

void MetricsCollector::onPlantAdventure(int i_levelId, const PlantAdventureLogInfo& i_info)
{
	LogServer::Instance()->AppendMsg("plant_adventure").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << i_levelId;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_info.ObjectID;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_info.ObjectCount;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_info.coins;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_info.gemscost;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onPlantPackageBuy(PlantPackage* i_package)
{
	if (i_package == NULL)
		return;
	std::stringstream stream;
	AppendLogHead("plantpackagebuy");
	LogServer::Instance()->AppendMsg(i_package->plantName.c_str());
	stream.str("");
	stream << i_package->plantLevel;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_package->buyAvatar;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_package->plantLevelCost;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_package->plantLevelPrice;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_package->avatarCost;
	LogServer::Instance()->AppendMsg(stream.str());
	stream.str("");
	stream << i_package->avatarPrice;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onGameBegin()
{
	LogServer::Instance()->AppendMsg("game_begin").AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	std::stringstream stream;
	stream.str("");
	stream << 0L;
	LogServer::Instance()->AppendMsg(stream.str());
	time_t now = time(NULL);
	stream.str("");
	stream << now;
	LogServer::Instance()->AppendMsg(stream.str());
	std::string first;
	std::string second;
	std::string id = first + "-" + second;
	stream.str("");
	stream << id;
	LogServer::Instance()->AppendMsg(stream.str());
	std::string sessionId = gLawnApp->GetSessionId();
	stream.str("");
	stream << sessionId;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
}

void MetricsCollector::onItemCoinPurchase(const MagentoProductPropsPtr& product)
{
	if (!(bool)product)
		return;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int price = product->GetPriceInUSD(false);
	std::stringstream stream;
	if ("coin" == product->ObjectType || "stamina" == product->ObjectType || "gift" == product->ObjectType)
	{
		LogServer::Instance()->AppendMsg("coinsuse_2").AppendMsg(ProfileMgr::GetInstance().GetAccountName()).AppendMsg(m_ProductVersion);
		stream.str("");
		stream << product->ObjectItem;
		stream << product->ObjectCount;
		LogServer::Instance()->AppendMsg(stream.str());
		stream.str("");
		stream << (price < 0 ? 0 : price);
		LogServer::Instance()->AppendMsg(stream.str());
		stream.str("");
		stream << profile->GetNumCoins(false);
		LogServer::Instance()->AppendMsg(stream.str());
		LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
		LogServer::Instance()->SendMsg();
	}
}

void MetricsCollector::onGameReady()
{
	LogServer::Instance()->AppendMsg("game_ready").AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	long serverTime = gLawnApp->GetRealServerTime();
	std::stringstream stream;
	stream.str("");
	stream << serverTime;
	LogServer::Instance()->AppendMsg(stream.str());
	time_t now = time(NULL);
	stream.str("");
	stream << now;
	LogServer::Instance()->AppendMsg(stream.str());
	std::string first;
	std::string second;
	std::string id = first + "-" + second;
	stream.str("");
	stream << id;
	LogServer::Instance()->AppendMsg(stream.str());
	std::string sessionId = gLawnApp->GetSessionId();
	stream.str("");
	stream << sessionId;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
	BehaviorLog::funnel("GameReady");
}

void MetricsCollector::onGameEnd()
{
	LogServer::Instance()->AppendMsg("game_end").AppendMsg(m_ProductVersion);
	LogServer::Instance()->AppendMsg(Android::Util::GetPackageName());
	long serverTime = gLawnApp->GetRealServerTime();
	std::stringstream stream;
	stream.str("");
	stream << serverTime;
	LogServer::Instance()->AppendMsg(stream.str());
	time_t now = time(NULL);
	stream.str("");
	stream << now;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->AppendMsg(ProfileMgr::GetInstance().GetAccountName());
	std::string first;
	std::string second;
	std::string id = first + "-" + second;
	stream.str("");
	stream << id;
	LogServer::Instance()->AppendMsg(stream.str());
	std::string sessionId = gLawnApp->GetSessionId();
	stream.str("");
	stream << sessionId;
	LogServer::Instance()->AppendMsg(stream.str());
	LogServer::Instance()->SendMsg();
	BehaviorLog::gameEnd();
}
