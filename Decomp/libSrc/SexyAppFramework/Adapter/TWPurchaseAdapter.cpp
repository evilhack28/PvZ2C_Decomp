//
//  TWPurchaseAdapter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "drivers/app/android/JavaInterface.h"
#include "PurchaseAdapters.h"
#include "LawnApp.h"
#include "AuthMgr.h"
#include "MainMenu.h"
#include "TGALogMgr.h"
#include "MetricsCollector.h"
#include "DefineIDMgr.h"
#include "IdentifierMgr.h"
#include "NetworkMgr.h"
#include "PurchaseMgr.h"
#include "gameNetWork/NetworkMsgProcess.h"

using namespace Sexy;

std::map<std::string, std::string> TWPurchaseAdapter::PayCodeMapHD;
std::map<std::string, std::string> TWPurchaseAdapter::PayCodeMap;
std::string TWPurchaseAdapter::m_payCode;
JavaMethod<void> TWPurchaseAdapter::JavaInitializeSDK;
JavaMethod<void> TWPurchaseAdapter::JavaRequestPay;
JavaMethod<void> TWPurchaseAdapter::JavaQueryOrder;
JavaMethod<void> TWPurchaseAdapter::JavaOnExit;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetDeclare;
JavaMethod<void> TWPurchaseAdapter::JavaRequestValidationPay;
JavaMethod<unsigned char> TWPurchaseAdapter::JavaNeedPurchaseWhite;
JavaMethod<unsigned char> TWPurchaseAdapter::JavaNeedShowChannelActivity;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetChannelID;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetUniqueID;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetUniqueCharacterID;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetChannelUpdateUrl;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetTWRequestHead;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetDeviceID;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetSignature;
JavaMethod<void> TWPurchaseAdapter::JavaCheckRedeemOrders;
JavaMethod<jint> TWPurchaseAdapter::JavaGetRedeemOrders;
JavaMethod<void> TWPurchaseAdapter::JavaSetIDs;
JavaMethod<void> TWPurchaseAdapter::JavaShowGameCommunity;
JavaMethod<void> TWPurchaseAdapter::JavaConsume;
JavaMethod<void> TWPurchaseAdapter::JavaCheckSpecialRedeem;
JavaMethod<void> TWPurchaseAdapter::JavaCheckGameCenterStatus;
JavaMethod<jstring> TWPurchaseAdapter::JavaGetGameCenterUrl;

/////////////// Lifecycle ///////////////

TWPurchaseAdapter::TWPurchaseAdapter()
{
	__android_log_print(ANDROID_LOG_INFO, "TWPurchase", "Let's get retarded!");
	ConstructJava(Android::Util::GetJNIEnv(), "com/popcap/purchase/TW/TWPurchase", "(J)V", this);
	if (PayCodeMapHD.size() == 0)
	{
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds3", "40010909"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds.newer.present", "40010925"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds.advance.newer.present", "40010908"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds4", "40010904"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds5", "40010910"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds6", "40010906"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds.gemreturn", "40010901"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_1", "40010917"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_2", "40010912"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_3", "40010908"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_4", "40010908"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_5", "40010919"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_6", "40010924"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_7", "40010915"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_8", "40010905"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_9", "40010918"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_10", "40010907"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_11", "40010923"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_12", "40010913"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_13", "40010914"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_14", "40010907"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_15", "40010920"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_16", "40010921"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_17", "40010907"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_18", "40010907"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.chs.PVZ2.buy.mower", "40010911"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.chs.PVZ2.buy.present", "40010903"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.chs.PVZ2.buy.1000coins", "40010908"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.chs.PVZ2.buy.2000coins", "40010905"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.chs.PVZ2.buy.3000coins", "40010907"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds700", "40010927"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds1500", "40010928"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.pvpcoins1", "40010929"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.pvpcoins2", "40010930"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.pvpcoins3", "40010931"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.cukePackage", "40010948"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.sales1", "40010932"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.sales2", "40010933"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.sales3", "40010934"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.sales4", "40010942"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.sales5", "40010941"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time1", "40010935"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time2", "40010936"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time3", "40010937"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time4", "40010938"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time5", "40010939"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.coinplantpiece", "40010940"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.android.chs.PVZ2.MonthlySubs30", "40010943"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.android.chs.PVZ2.MonthlyVIPSubs30", "40010960"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds3000", "40010945"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds6000", "40010946"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds7500", "40010947"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.worldunlockpack1", "40010950"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.worldunlockpack2", "40010951"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.worldunlockpack3", "40010949"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv1", "40010953"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv2", "40010954"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv3", "40010955"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv4", "40010956"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv5", "40010957"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv6", "40010958"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv7", "40010959"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv8", "40010981"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv9", "40010982"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv10", "40010983"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2android.spring.offlinebundle", "40010955"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.redpack1", "40010961"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.redpack10", "40010962"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SpecialBundle", "40010963"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2.zongzi1", "40010964"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2.battlez.1", "40010966"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2.battlez.6", "40010967"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Lottery6", "40010970"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Lottery25", "40010971"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Lottery328", "40010984"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCard6", "40010968"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCard50", "40010969"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Bank30", "400109161"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.android.chs.PVZ2.MonthlyCardCM", "40010973"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle01", "40010974"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle02", "40010975"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle03", "40010976"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle04", "40010977"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle05", "40010978"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle06", "40010979"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretTreasure", "40010980"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman1", "40010994"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman12", "40010995"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman88", "40010996"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman168", "40010997"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman248", "40010998"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearLuckyBag45", "40010992"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle12", "40010985"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle30", "40010986"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle45", "40010987"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle68", "40010988"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle128", "40010989"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle348", "40010990"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EndlessBundle388", "40010991"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewRecallBank18", "40010999"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallGemBundle6", "400109100"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallGemBundle30", "400109101"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallGemBundle68", "400109102"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallLiquidBundle6", "400109106"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallLiquidBundle30", "400109107"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallLiquidBundle68", "400109108"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallPlantBundle6", "400109103"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallPlantBundle30", "400109104"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.RecallPlantBundle68", "400109105"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.bearberryBundle128", "400109109"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Pennyshandbook", "400109110"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretBundle01", "400109111"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretBundle02", "400109112"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretBundle03", "400109113"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretBundle04", "400109114"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretBundle05", "400109115"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MysteryCrystal01", "400109116"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MysteryCrystal02", "400109117"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MysteryCrystal03", "400109118"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCardSpecial01", "400109119"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCardSpecial02", "400109120"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCardSpecial03", "400109121"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra1", "400109122"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra2", "400109123"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra3", "400109124"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra4", "400109125"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra5", "400109126"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra6", "400109127"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra7", "400109128"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra8", "400109129"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra9", "400109130"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra10", "400109131"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra11", "400109132"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra12", "400109133"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra13", "400109134"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DangerRoomSpecialOfferExtra14", "400109135"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearLionDance01", "400109139"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearLionDance6", "400109140"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearLionDance30", "400109141"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearLionDance68", "400109142"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNomal1", "400109180"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNomal6", "400109177"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNomal30", "400109178"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNomal68", "400109179"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.CallofWishLimit30", "400109150"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.CallofWishLimit68", "400109151"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.CallofWishLimit128", "400109152"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.CallofWishDaily6", "400109147"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.CallofWishDaily12", "400109148"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.CallofWishDaily30", "400109149"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle01", "400109153"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle02", "400109154"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle03", "400109155"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle04", "400109156"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle05", "400109157"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle06", "400109158"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle08", "400109174"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle09", "400109160"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle010", "400109175"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle011", "400109176"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle012", "400109187"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle013", "400109193"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle014", "400109194"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle015", "400109202"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle016", "400109219"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle017", "400109224"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle018", "400109225"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle020", "400109276"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle021", "400109286"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle022", "400109320"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArtifactBundle023", "400109325"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.pvz2.zongzi12", "400109303"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EasterEgg30", "400109304"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EasterEgg68", "400109305"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SmashGoldenEggs6", "400109162"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SmashGoldenEggs30", "400109163"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SmashGoldenEggs68", "400109164"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SmashGoldenEggs128", "400109165"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArborDayKettle1", "400109167"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArborDayKettle6", "400109168"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArborDayKettle30", "400109169"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.ArborDayKettle68", "400109170"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GrowthPackage1", "400109171"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GrowthPackage6", "400109172"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GrowthPackage30", "400109173"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.summercamp68", "400109181"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.summercamp6", "400109182"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.summercamp8", "400109183"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.summercamp18", "400109184"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.summercamp45", "400109185"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.summercamp78", "400109186"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LimitedSummon6", "400109188"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LimitedSummon30", "400109189"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LimitedSummon98", "400109190"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LimitedSummon328", "400109191"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LimitedSummonVIP30", "400109192"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HappyFiesta6", "400109195"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HappyFiesta30", "400109196"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HappyFiesta68", "400109197"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HappyFiesta128", "400109198"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HappyFiesta328", "400109199"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HappyFiesta648", "400109200"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TimeMystery45", "400109201"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearGoods6", "400109203"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearGoods30", "400109204"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearGoods68", "400109205"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearGoods128", "400109206"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearGoods328", "400109207"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearGoods648", "400109208"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.newpvpbattlepass68", "400109209"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.newpvpbattlepass6", "400109210"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.newpvpbattlepass8", "400109211"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.newpvpbattlepass18", "400109212"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.newpvpbattlepass45", "400109213"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.newpvpbattlepass78", "400109214"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNewyear6", "400109215"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNewyear30", "400109216"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNewyear68", "400109217"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelofTheDayNewyear1", "400109218"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GeneCultivate6", "400109220"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GeneCultivate30", "400109221"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GeneCultivate68", "400109222"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GeneCultivate128", "400109223"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DuelChest3", "400109226"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DuelChest4", "400109227"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_egypt0", "400109228"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_egypt1", "400109229"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_egypt2", "400109230"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_pirate0", "400109231"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_pirate1", "400109232"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_pirate2", "400109233"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_cowboy0", "400109234"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_cowboy1", "400109235"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_cowboy2", "400109236"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_kongfu0", "400109237"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_kongfu1", "400109238"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_kongfu2", "400109239"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_future0", "400109240"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_future1", "400109241"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_future2", "400109242"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_dark0", "400109243"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_dark1", "400109244"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_dark2", "400109245"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_beach0", "400109246"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_beach1", "400109247"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_beach2", "400109248"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_iceage0", "400109249"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_iceage1", "400109250"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_iceage2", "400109251"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_skycity0", "400109252"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_skycity1", "400109253"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_skycity2", "400109254"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_lostcity0", "400109255"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_lostcity1", "400109256"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_lostcity2", "400109257"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_eighties0", "400109258"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_eighties1", "400109259"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_eighties2", "400109260"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_dino0", "400109261"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_dino1", "400109262"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_dino2", "400109263"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_modern0", "400109264"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_modern1", "400109265"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_modern2", "400109266"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_steam0", "400109267"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_steam1", "400109268"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_steam2", "400109269"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_renai0", "400109270"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_renai1", "400109271"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_renai2", "400109272"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_heian0", "400109273"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_heian1", "400109274"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.LevelPackage_heian2", "400109275"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreasureBowl6", "400109277"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreasureBowl30", "400109278"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreasureBowl68", "400109279"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreasureBowl128", "400109280"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreviFountain06", "400109281"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreviFountain68", "400109282"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreviFountain328", "400109283"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.TreviFountain648", "400109284"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PlantCultivate20", "400109285"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn1", "400109287"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn2", "400109288"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn3", "400109289"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn4", "400109290"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn5", "400109291"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn6", "400109292"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn7", "400109293"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn8", "400109294"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn9", "400109295"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn10", "400109296"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn11", "400109297"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.GiftFoReturn12", "400109298"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PartyEpsActivity6", "400109299"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PartyEpsActivity30", "400109300"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PartyEpsActivity68", "400109301"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PartyEpsActivity128", "400109302"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.EasterEgg06", "400109306"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DaveKitchen6", "400109307"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DaveKitchen68", "400109308"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DragonClanTreasures45", "400109309"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DragonClanTreasures68", "400109310"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DragonClanTreasures30", "400109311"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DragonClanTreasures60", "400109312"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DragonClanTreasures128", "400109313"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DressShop6", "400109314"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DressShop30", "400109315"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DressShop68", "400109316"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DressShop128", "400109317"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DressShop328", "400109318"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.DressShop648", "400109319"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.JuBaoPavilion30", "400109321"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.JuBaoPavilion98", "400109322"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.JuBaoPavilion328", "400109323"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.JuBaoPavilion648", "400109324"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.FutureGiftBox6", "400109325"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.FutureGiftBox30", "400109326"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.FutureGiftBox98", "400109327"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.FutureGiftBox128", "400109328"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.01luckBox68", "400109335"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.02luckBox68", "400109336"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.03luckBox68", "400109337"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.04luckBox68", "400109338"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PennyGiftBox30", "409109330"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PennyGiftBox68", "409109331"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PennyGiftBox198", "409109332"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PennyGiftBox328", "409109333"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.PennyGiftBox648", "409109334"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HarvestBattle6", "400109339"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HarvestBattle30", "400109340"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HarvestBattle98", "400109341"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HarvestBattle45", "400109342"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.HarvestBattle68", "400109343"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.WonderfulNight6", "400109344"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.WonderfulNight30", "400109345"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.WonderfulNight98", "400109346"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.WonderfulNight45", "400109347"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.WonderfulNight198", "400109348"));
	}
	if (PayCodeMap.size() == 0)
	{
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds3", "40010809"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds.newer.present", "40010825"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds.advance.newer.present", "40010808"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds4", "40010804"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds5", "40010810"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds6", "40010806"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds.gemreturn", "40010801"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_1", "40010817"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_2", "40010812"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_3", "40010808"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_4", "40010808"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_5", "40010819"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_6", "40010824"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_7", "40010815"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_8", "40010805"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_9", "40010818"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_10", "40010807"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_11", "40010823"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_12", "40010813"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_13", "40010814"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_14", "40010807"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_15", "40010820"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_16", "40010821"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_17", "40010807"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.money.planttrial_18", "40010807"));
		PayCodeMap.insert(std::make_pair("com.popcap.chs.PVZ2.buy.mower", "40010811"));
		PayCodeMap.insert(std::make_pair("com.popcap.chs.PVZ2.buy.present", "40010803"));
		PayCodeMap.insert(std::make_pair("com.popcap.chs.PVZ2.buy.1000coins", "40010808"));
		PayCodeMap.insert(std::make_pair("com.popcap.chs.PVZ2.buy.2000coins", "40010805"));
		PayCodeMap.insert(std::make_pair("com.popcap.chs.PVZ2.buy.3000coins", "40010807"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds700", "40010827"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds1500", "40010828"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.pvpcoins1", "40010829"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.pvpcoins2", "40010830"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.pvpcoins3", "40010831"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.cukePackage", "40010848"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.sales1", "40010832"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.sales2", "40010833"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.sales3", "40010834"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.sales4", "40010842"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.sales5", "40010841"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time1", "40010835"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time2", "40010836"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time3", "40010837"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time4", "40010838"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.chs.PVZ2.money.pvp_finish_time5", "40010839"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.coinplantpiece", "40010840"));
		PayCodeMap.insert(std::make_pair("com.popcap.android.chs.PVZ2.MonthlySubs30", "40010843"));
		PayCodeMap.insert(std::make_pair("com.popcap.android.chs.PVZ2.MonthlyVIPSubs30", "40010960"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds3000", "40010845"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds6000", "40010846"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.diamonds7500", "40010847"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.worldunlockpack1", "40010850"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.worldunlockpack2", "40010851"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.worldunlockpack3", "40010849"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv1", "40010853"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv2", "40010854"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv3", "40010855"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv4", "40010856"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv5", "40010857"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv6", "40010858"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv7", "40010859"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv8", "40010981"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv9", "40010982"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.gempackagelv10", "40010983"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2android.spring.offlinebundle", "40010855"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2.battlez.1", "40010866"));
		PayCodeMap.insert(std::make_pair("com.popcap.pvz2.battlez.6", "40010867"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Lottery6", "40010870"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Lottery25", "40010871"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Lottery328", "40010984"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCard6", "40010868"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.MonthlyCard50", "40010869"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Bank30", "400109161"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle01", "40010874"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle02", "40010875"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle03", "40010876"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle04", "40010877"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle05", "40010878"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewcomerBundle06", "40010879"));
		PayCodeMap.insert(std::make_pair("com.popcap.ios.chs.PVZ2.SecretTreasure", "40010980"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman1", "40010994"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman12", "40010995"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman88", "40010996"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman168", "40010997"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.Richman248", "40010998"));
		PayCodeMapHD.insert(std::make_pair("com.popcap.ios.chs.PVZ2.NewYearLuckyBag45", "40010992"));
	}
}

TWPurchaseAdapter::~TWPurchaseAdapter()
{
}

/////////////// Accessors ///////////////

bool TWPurchaseAdapter::CanPay()
{
	return true;
}

std::string TWPurchaseAdapter::GetPurchasePlatform()
{
	return "TW";
}

int TWPurchaseAdapter::GetTodayRechargeMax()
{
	return 100;
}

int TWPurchaseAdapter::GetMonthRechargeMax()
{
	return 300;
}

SexyString TWPurchaseAdapter::GetAboutContentStringId()
{
	return UTF8StringToSexyString(GetDeclare());
}

bool TWPurchaseAdapter::NeedShowDialog()
{
	return true;
}

bool TWPurchaseAdapter::NeedPurchaseWhite()
{
	return JavaNeedPurchaseWhite(Android::Util::GetJNIEnv(), mJavaObject);
}

std::string TWPurchaseAdapter::GetChannelID()
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jChannelId = JavaGetChannelID(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jChannelId, NULL);
	std::string channelId(chars);
	env->ReleaseStringUTFChars(jChannelId, chars);
	return channelId;
}

void TWPurchaseAdapter::CheckRedeemOrders()
{
	JavaCheckRedeemOrders(Android::Util::GetJNIEnv(), mJavaObject);
}

std::string TWPurchaseAdapter::GetDeclare()
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetDeclare(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetUniqueCharacterID()
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetUniqueCharacterID(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetUniqueID()
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetUniqueID(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetChannelUpdateUrl()
{
	TodHesitationTrace("TWPurchaseAdapter::GetChannelUpdateUrl");
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetChannelUpdateUrl(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetTWRequestHead()
{
	TodHesitationTrace("TWPurchaseAdapter::GetTWRequestHead");
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetTWRequestHead(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetDeviceID()
{
	TodHesitationTrace("TWPurchaseAdapter::GetDeviceID");
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetDeviceID(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetSignature()
{
	TodHesitationTrace("TWPurchaseAdapter::GetSignature");
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetSignature(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

std::string TWPurchaseAdapter::GetGameCenterUrl()
{
	TodHesitationTrace("TWPurchaseAdapter::GetGameCenterUrl");
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jValue = JavaGetGameCenterUrl(env, mJavaObject);
	const char* chars = env->GetStringUTFChars(jValue, NULL);
	std::string value(chars);
	env->ReleaseStringUTFChars(jValue, chars);
	return value;
}

bool TWPurchaseAdapter::NeedShowChannelActivity()
{
	return JavaNeedShowChannelActivity(Android::Util::GetJNIEnv(), mJavaObject);
}

/////////////// Purchase ///////////////

bool TWPurchaseAdapter::ExitGame()
{
	JavaOnExit(Android::Util::GetJNIEnv(), mJavaObject);
	return true;
}

void TWPurchaseAdapter::ShowGameCommunity()
{
	JavaShowGameCommunity(Android::Util::GetJNIEnv(), mJavaObject);
}

void TWPurchaseAdapter::Consume(const std::string& i_payCode, const std::string& i_orderNumber)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "Consume( %s, %s )", i_payCode.c_str(), i_orderNumber.c_str());
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jPayCode = env->NewStringUTF(i_payCode.c_str());
	jstring jOrderNumber = env->NewStringUTF(i_orderNumber.c_str());
	JavaConsume(env, mJavaObject, jPayCode, jOrderNumber);
	env->DeleteLocalRef(jPayCode);
	env->DeleteLocalRef(jOrderNumber);
}

void TWPurchaseAdapter::QueryOrder(const std::string& productId)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "QueryOrder( %s )", productId.c_str());
	ProductInfo info = GetProductInfo(productId);
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jProductCode = env->NewStringUTF(info.productCode.c_str());
	JavaQueryOrder(env, mJavaObject, jProductCode);
	env->DeleteLocalRef(jProductCode);
}

void TWPurchaseAdapter::CheckSpecialRedeem()
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "CheckSpecialRedeem!!!");
	JavaCheckSpecialRedeem(Android::Util::GetJNIEnv(), mJavaObject);
}

void TWPurchaseAdapter::CheckGameCenterStatus()
{
	JavaCheckGameCenterStatus(Android::Util::GetJNIEnv(), mJavaObject);
}

/////////////// Hooks ///////////////

void TWPurchaseAdapter::ExitGameHook(JNIEnv* env, jobject javaObject, jlong nativeObject)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "ExitGameHook");
	gLawnApp->onConfirmExitGame();
}

void TWPurchaseAdapter::CallCertificationHook(JNIEnv* env, jobject javaObject, unsigned char i_authed, unsigned char i_illegal)
{
	AuthMgr::GetInstance().SetAuthInfo(i_authed != 0, i_illegal != 0);
}

void TWPurchaseAdapter::CheckSpecialRedeemHook(JNIEnv* env, jobject javaObject, unsigned char i_success)
{
	gMessageRouter->Post(Message::CheckRedeemFinished, i_success);
}

void TWPurchaseAdapter::CheckGameCenterStatusHook(JNIEnv* env, jobject javaObject, unsigned char i_success)
{
	gMessageRouter->Post(Message::CheckGameCenterFinished, i_success);
}

/////////////// Java ///////////////

void TWPurchaseAdapter::BindJavaMethods(JNIEnv* env, const JavaClass& javaClass)
{
	JavaInitializeSDK.init(env, javaClass, "InitializeSDK", "(Ljava/lang/String;)V");
	JavaRequestPay.init(env, javaClass, "RequestPay", "(Ljava/lang/String;Ljava/lang/String;)V");
	JavaQueryOrder.init(env, javaClass, "QueryOrder", "(Ljava/lang/String;)V");
	JavaOnExit.init(env, javaClass, "OnExit", "()V");
	JavaGetDeclare.init(env, javaClass, "GetDeclare", "()Ljava/lang/String;");
	JavaRequestValidationPay.init(env, javaClass, "RequestValidationPay", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
	JavaNeedPurchaseWhite.init(env, javaClass, "NeedPurchaseWhite", "()Z");
	JavaNeedShowChannelActivity.init(env, javaClass, "NeedShowChannelActivity", "()Z");
	JavaGetChannelID.init(env, javaClass, "GetChannelID", "()Ljava/lang/String;");
	JavaGetUniqueID.init(env, javaClass, "GetUniqueID", "()Ljava/lang/String;");
	JavaGetUniqueCharacterID.init(env, javaClass, "GetUniqueCharacterID", "()Ljava/lang/String;");
	JavaGetChannelUpdateUrl.init(env, javaClass, "GetChannelUpdateUrl", "()Ljava/lang/String;");
	JavaGetTWRequestHead.init(env, javaClass, "GetTWRequestHead", "()Ljava/lang/String;");
	JavaGetDeviceID.init(env, javaClass, "GetDeviceID", "()Ljava/lang/String;");
	JavaGetSignature.init(env, javaClass, "GetSignature", "()Ljava/lang/String;");
	JavaCheckRedeemOrders.init(env, javaClass, "CheckRedeemOrders", "()V");
	JavaGetRedeemOrders.init(env, javaClass, "GetRedeemOrders", "(Ljava/util/ArrayList;Ljava/util/ArrayList;Ljava/util/ArrayList;)I");
	JavaSetIDs.init(env, javaClass, "SetIDs", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
	JavaShowGameCommunity.init(env, javaClass, "ShowGameCommunity", "()V");
	JavaConsume.init(env, javaClass, "Consume", "(Ljava/lang/String;Ljava/lang/String;)V");
	JavaCheckSpecialRedeem.init(env, javaClass, "CheckSpecialRedeem", "()V");
	JavaCheckGameCenterStatus.init(env, javaClass, "CheckGameCenterStatus", "()V");
	JavaGetGameCenterUrl.init(env, javaClass, "GetGameCenterUrl", "()Ljava/lang/String;");
}

void TWPurchaseAdapter::BindNativeMethods(JNIEnv* env, const JavaClass& javaClass)
{
	JNINativeMethod methods[] =
	{
		{ "FirePaymentComplete", "(JILjava/lang/String;Ljava/lang/String;)V", (void*)PaymentHook },
		{ "FireValidationPaymentComplete", "(JILjava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V", (void*)ValidationPaymentHook },
		{ "Native_ExitGame", "(J)V", (void*)ExitGameHook },
		{ "Native_SDKInitStart", "(J)V", (void*)SDKInitStartHook },
		{ "Native_SDKInitEnd", "(JI)V", (void*)SDKInitEndHook },
		{ "Native_SDKLoginStart", "(J)V", (void*)SDKLoginStartHook },
		{ "Native_SDKLoginEnd", "(JILjava/lang/String;)V", (void*)SDKLoginEndHook },
		{ "Native_SDKQueryOrder", "(Ljava/lang/String;I)V", (void*)SDKQueryOrderHook },
		{ "Native_CallCertification", "(ZZ)V", (void*)CallCertificationHook },
		{ "Native_CheckSpecialRedeem", "(Z)V", (void*)CheckSpecialRedeemHook },
		{ "Native_CheckGameCenterStatus", "(Z)V", (void*)CheckGameCenterStatusHook },
		{ "Native_GetGameCenterUrl", "(Ljava/lang/String;)V", (void*)GetGameCenterUrlHook },
	};

	javaClass.registerNatives(methods, 12);
}

void TWPurchaseAdapter::SDKInitStartHook(JNIEnv* env, jobject javaObject, jlong nativeObject)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "SDKInitStartHook");
	gMessageRouter->Post(Message::AndroidSDKInit, 0, 0);
}

void TWPurchaseAdapter::SDKLoginStartHook(JNIEnv* env, jobject javaObject, jlong nativeObject)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "SDKLoginStartHook");
	TGAAppLaunch launch;
	launch._step = "4";
	TGALogMgr::GetInstance().LogAppLaunch(launch);
	gMessageRouter->Post(Message::AndroidSDKLogin, 0, 0);
}

void TWPurchaseAdapter::SDKInitEndHook(JNIEnv* env, jobject javaObject, jlong nativeObject, jint resultCode)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "SDKInitEndHook");
	if (resultCode == 1)
		AuthMgr::GetInstance().SetNoAuth(true);
	TGAAppLaunch launch;
	launch._step = "3";
	TGALogMgr::GetInstance().LogAppLaunch(launch);
	gMessageRouter->Post(Message::AndroidSDKInit, 1, resultCode);
}

void TWPurchaseAdapter::SDKLoginEndHook(JNIEnv* env, jobject javaObject, jlong nativeObject, jint resultCode, jstring jToken)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "SDKLoginEndHook");
	TGAAppLaunch launch;
	launch._step = "5";
	TGALogMgr::GetInstance().LogAppLaunch(launch);
	gMessageRouter->Post(Message::AndroidSDKLogin, 1, resultCode);
	gLawnApp->SetLoginSuccess(resultCode == 0);
	std::string token;
	Android::Util::StringFromJString(env, token, jToken);
	AuthMgr::GetInstance().SetToken(token);
}

void TWPurchaseAdapter::SDKQueryOrderHook(JNIEnv* env, jobject javaObject, jstring jOrderId, jint resultCode)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "SDKQueryOrderHook");
	std::string orderId;
	Android::Util::StringFromJString(env, orderId, jOrderId);
	gMessageRouter->Post(Message::AndroidSDKQueryOrder, orderId, resultCode);
}

void TWPurchaseAdapter::GetGameCenterUrlHook(JNIEnv* env, jobject javaObject, jstring jUrl)
{
	std::string url;
	Android::Util::StringFromJString(env, url, jUrl);
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "GetGameCenterUrl( %s )", url.c_str());
	gMessageRouter->Post(Message::GetGameCenterUrlFinished, url);
}

void TWPurchaseAdapter::SetIDsInTwSDK(bool i_enabled)
{
	if (i_enabled)
	{
		JNIEnv* env = Android::Util::GetJNIEnv();
		jstring jDefineId = env->NewStringUTF(DefineIDMgr::GetInstance().GetNewUserDefineID().c_str());
		jstring jUserId = env->NewStringUTF(NetworkMgr::Instance()->GetNewNetWorkProcess()->INetworkMsgProcess::GetPlayUserId().c_str());
		jstring jUUID = env->NewStringUTF(IdentifierMgr::GetInstance().GetUUID().c_str());
		JavaSetIDs(env, mJavaObject, jDefineId, jUserId, jUUID);
		env->DeleteLocalRef(jDefineId);
		env->DeleteLocalRef(jUserId);
		env->DeleteLocalRef(jUUID);
	}
}

/////////////// Purchase ///////////////

void TWPurchaseAdapter::Initialize()
{
	IPurchaseAdapter::Initialize();
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "Initialize");
	JNIEnv* env = Android::Util::GetJNIEnv();
	std::string channelId = "";
	if (gLawnApp->IsPlatformHD())
		channelId = "109";
	else
		channelId = "108";
	jstring jChannelId = env->NewStringUTF(channelId.c_str());
	JavaInitializeSDK(env, mJavaObject, jChannelId);
	TGAAppLaunch launch;
	launch._step = "2";
	TGALogMgr::GetInstance().LogAppLaunch(launch);
	gMessageRouter->Subscribe(&Message::LoginiCloudServerFinish, Sexy::MakeDelegate(*this, &TWPurchaseAdapter::SetIDsInTwSDK));
}

std::string TWPurchaseAdapter::GetSkuFromPayCode(const std::string& i_payCode)
{
	if (gLawnApp->IsPlatformHD())
	{
		if (i_payCode == "40010907")
			return "planttrial_special";
		std::map<std::string, std::string>::iterator it = PayCodeMapHD.begin();
		while (it != PayCodeMapHD.end())
		{
			if (it->second == i_payCode)
				return it->first;
			++it;
		}
	}
	else
	{
		if (i_payCode == "40010807")
			return "planttrial_special";
		std::map<std::string, std::string>::iterator it = PayCodeMap.begin();
		while (it != PayCodeMap.end())
		{
			if (it->second == i_payCode)
				return it->first;
			++it;
		}
	}
	return "";
}

int TWPurchaseAdapter::GetRedeemOrders(std::map<std::string, RedeemInfo>& validOrders)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	jclass listClass = env->FindClass("java/util/ArrayList");
	jmethodID listCtor = env->GetMethodID(listClass, "<init>", "()V");
	jobject keyList = env->NewObject(listClass, listCtor, "");
	jobject payCodeList = env->NewObject(listClass, listCtor, "");
	jobject orderNumberList = env->NewObject(listClass, listCtor, "");
	int count = JavaGetRedeemOrders(env, mJavaObject, keyList, payCodeList, orderNumberList);
	if (count > 0)
	{
		jmethodID listGet = env->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
		for (int i = 0; i < count; i++)
		{
			jstring jKey = (jstring)env->CallObjectMethod(keyList, listGet, i);
			jstring jPayCode = (jstring)env->CallObjectMethod(payCodeList, listGet, i);
			jstring jOrderNumber = (jstring)env->CallObjectMethod(orderNumberList, listGet, i);
			std::string key;
			std::string payCode;
			std::string orderNumber;
			Android::Util::StringFromJString(env, key, jKey);
			Android::Util::StringFromJString(env, payCode, jPayCode);
			Android::Util::StringFromJString(env, orderNumber, jOrderNumber);
			PaymentResultInfo info;
			info.payCode = payCode;
			gLawnApp->SetPaymentResultInfo(info);
			RedeemInfo redeemInfo;
			redeemInfo.payCode = GetSkuFromPayCode(payCode);
			redeemInfo.orderNumber = orderNumber;
			validOrders.insert(std::make_pair(key, redeemInfo));
			env->DeleteLocalRef(jKey);
			env->DeleteLocalRef(jPayCode);
			env->DeleteLocalRef(jOrderNumber);
		}
	}
	return count;
}

ProductInfo TWPurchaseAdapter::GetProductInfo(const std::string& productId)
{
	ProductInfo info = IPurchaseAdapter::GetProductInfo(productId);
	if (gLawnApp->IsPlatformHD())
	{
		std::map<std::string, std::string>::iterator it = PayCodeMapHD.find(productId);
		if (it != PayCodeMapHD.end())
			info.productCode = it->second;
	}
	else
	{
		std::map<std::string, std::string>::iterator it = PayCodeMap.find(productId);
		if (it != PayCodeMap.end())
			info.productCode = it->second;
	}
	return info;
}

void TWPurchaseAdapter::RequestPay(const std::string& productId, const std::string& orderNumber)
{
	IPurchaseAdapter::RequestPay(productId, orderNumber);
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "RequestPay( %s )", productId.c_str());
	ProductInfo info = GetProductInfo(productId);
	m_payCode = info.productCode;
	TGALogMgr::GetInstance().LogSegments(10025, 0, m_payCode);
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jProductCode = env->NewStringUTF(info.productCode.c_str());
	jstring jOrderNumber = env->NewStringUTF(orderNumber.c_str());
	JavaRequestPay(env, mJavaObject, jProductCode, jOrderNumber);
	env->DeleteLocalRef(jProductCode);
	env->DeleteLocalRef(jOrderNumber);
}

void TWPurchaseAdapter::RequestValidationPayment(const std::string& productId, const std::string& i_orderId, const std::string& i_userId)
{
	IPurchaseAdapter::RequestPay(productId, i_orderId);
	std::string orderKey = productId + "_" + i_userId;
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "RequestValidationPay( %s )", productId.c_str());
	ProductInfo info = GetProductInfo(productId);
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring jProductCode = env->NewStringUTF(info.productCode.c_str());
	jstring jOrderId = env->NewStringUTF(i_orderId.c_str());
	jstring jOrderKey = env->NewStringUTF(orderKey.c_str());
	JavaRequestValidationPay(env, mJavaObject, jProductCode, jOrderId, jOrderKey);
	env->DeleteLocalRef(jProductCode);
	env->DeleteLocalRef(jOrderId);
	env->DeleteLocalRef(jOrderKey);
}

/////////////// Payment hooks ///////////////

void TWPurchaseAdapter::PaymentHook(JNIEnv* env, jobject javaObject, jlong nativeObject, jint resultCode, jstring jOrderId, jstring jPayType)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "PaymentHook( %d )", resultCode);
	std::string orderId;
	Android::Util::StringFromJString(env, orderId, jOrderId);
	std::string payType;
	Android::Util::StringFromJString(env, payType, jPayType);
	__android_log_print(ANDROID_LOG_VERBOSE, "TWPurchase", "PayOrderId: %s, PayTypeId: %s", orderId.c_str(), payType.c_str());

	std::stringstream stream;
	stream << resultCode;
	PaymentResultInfo info;
	info.resultCode = stream.str();
	info.orderId = orderId;
	info.payType = payType;
	info.payCode = m_payCode;
	gLawnApp->SetPaymentResultInfo(info);

	std::string receipt = "";
	IPurchaseAdapter* adapter = (IPurchaseAdapter*)nativeObject;
	switch (resultCode)
	{
	case BILLING_RESULT_SUCCESS:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentComplete, receipt);
		break;
	case BILLING_RESULT_FAILED:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::Error);
		break;
	case BILLING_RESULT_CANCELED:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::Canceled);
		break;
	case BILLING_RESULT_ALREADY_PAID:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::AlreadyPaid);
		break;
	}
}

void TWPurchaseAdapter::ValidationPaymentHook(JNIEnv* env, jobject javaObject, jlong nativeObject, jint resultCode, jstring jOrderId, jstring jPayType, jstring jChannelId, unsigned char i_isOnlinePay)
{
	std::string orderId;
	Android::Util::StringFromJString(env, orderId, jOrderId);
	std::string payType;
	Android::Util::StringFromJString(env, payType, jPayType);
	std::string channelId;
	Android::Util::StringFromJString(env, channelId, jChannelId);

	std::stringstream stream;
	stream << resultCode;
	PaymentResultInfo info;
	info.resultCode = stream.str();
	info.orderId = orderId;
	info.payType = payType;
	gLawnApp->SetPaymentResultInfo(info);
	PurchaseMgr::GetInstance().SetOrderId(orderId);
	PurchaseMgr::GetInstance().SetChannelId(channelId);
	PurchaseMgr::GetInstance().SetIsOnlinePay(i_isOnlinePay != 0);

	std::string receipt = "";
	IPurchaseAdapter* adapter = (IPurchaseAdapter*)nativeObject;
	switch (resultCode)
	{
	case BILLING_RESULT_SUCCESS:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentComplete, receipt);
		break;
	case BILLING_RESULT_FAILED:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::Error);
		break;
	case BILLING_RESULT_CANCELED:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::Canceled);
		break;
	case BILLING_RESULT_ALREADY_PAID:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::AlreadyPaid);
		break;
	}
}

