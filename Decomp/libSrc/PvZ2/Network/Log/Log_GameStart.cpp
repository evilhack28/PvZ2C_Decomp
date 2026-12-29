//
//  Log_GameStart.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LogCollector/LogCollector.h"
#include "DNode/DValue.h"

/////////////// Info ///////////////

Log_GameStart& Log_GameStart::getBehavior(OUT_PARAM DValue& value)
{
	if (value.isDValueMap())
	{
		DValueMap& aMap = value.asDValueMap();
		aMap["Behavior_ID"] = "GameStart";
		aMap["OS_Version"] = getOSVersion();
		aMap["Device_Model"] = getDeviceModel();
		aMap["Connect_type"] = getConnectType();
		aMap["Local_IP"] = getLocalIP();
		aMap["Public_IP"] = getPublicIP();
		aMap["CPU"] = getCPU();
		aMap["GPU_Model"] = getGPUModel();
		aMap["Resolution_of_Screen"] = getResolutionOfScreen();
		aMap["Memory"] = getMemory();
		aMap["Storage"] = getStorage();
	}
	return *this;
}
