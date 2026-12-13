//
//  S2C_ICloud_Service_Status.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-21.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_ICloud_Service_Status);

void S2C_ICloud_Service_Status::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_ICloud_Service_Status);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_gemRestoreStatus, re);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_ifengfengStatus, iae);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_stoneTabStatus, el);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_forceLuaStatus, lp);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_forceConfigStatus, cp);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_coderewardStatus, cr);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_adsMapStatus, adm);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_adsMapRate, admr);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_adsMissionStatus, adms);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_adsMissionLimit, adl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_adsMapLimit, adwm);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_adsPauseStatus, adf);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_adsGameStartStatus, adt);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_adsTotalRate, adrate);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_maxAdPerDay, admm);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<std::string>, m_adBlackList, adbl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<std::string>, m_watchADBlackList, wadbl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_bNeedVersionLimit, vco);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_bShowDIYMotivateButton, diywebs);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_strMaxVersion, maxv);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_strMinVersion, minv);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_updateRsbStatus, rve);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_authStatus, ats);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_authInterval, ail);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_syncActions, sac);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_isShowNewAvatarSwitch, nas);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_payCheckChannel, idtc);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_adsBoxStatus, adbs);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::wstring, m_authLimitDesc, adec);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::wstring, m_authDesc, ides);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_diyDefatulURL, diy1);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_customLevelEvaluationParam, diypar);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_specialBackground, isb);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_reconnect, reconnect);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_hmdEventOpen, hmd);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_smfs, smfs);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_free_chest_gacha, fcg);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_plant_adventure_skip, pas);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_battle_start, bs);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_world_select, ws);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_battle_statement, bas);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_challenge, cha);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Ads_dailysign, dsg);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Show_GM_Info, sgi);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Show_GM_Info_SettingDialog, sgi2);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Show_Logout, sgi3);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Show_GM_Info_Complain, sgi4);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_sgi5, sgi5);
	REFLECTION_CLASSBUILDER_END(S2C_ICloud_Service_Status);
}
