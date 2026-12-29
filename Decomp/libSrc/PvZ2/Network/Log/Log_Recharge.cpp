//
//  Log_Recharge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LogCollector/LogCollector.h"
#include "DNode/DValue.h"

/////////////// Info ///////////////

Log_Recharge& Log_Recharge::getRechargeInfo(const RechargeInfo& rechargeInfo, OUT_PARAM DValue& value)
{
	DValueMap& aMap = value.asDValueMap();
	aMap["Pay_SN"] = rechargeInfo.paySN;
	aMap["Is_success"] = (int)rechargeInfo.isSuccess;
	aMap["SKU_ID"] = rechargeInfo.SKU_ID;
	aMap["Unit_price"] = rechargeInfo.unit_price;
	aMap["Pay_Source"] = rechargeInfo.pay_source;
	aMap["Platform"] = rechargeInfo.platform;
	aMap["Return_code"] = rechargeInfo.return_code;
	aMap["Level"] = rechargeInfo.level;
	aMap["VIP_level_before"] = rechargeInfo.beforeLevel;
	aMap["VIP_level_after"] = rechargeInfo.afterLevel;
	return *this;
}
