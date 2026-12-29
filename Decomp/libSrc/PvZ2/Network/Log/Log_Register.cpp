//
//  Log_Register.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LogCollector/LogCollector.h"
#include "DNode/DValue.h"

/////////////// Info ///////////////

Log_Register& Log_Register::getBasicInfo(OUT_PARAM DValue& value)
{
	super::getBasicInfo(value);
	value.asDValueMap()["Server_ID"] = getServerID();
	return *this;
}

Log_Register& Log_Register::getBehavior(OUT_PARAM DValue& value)
{
	if (value.isDValueMap())
	{
		DValueMap& aMap = value.asDValueMap();
		aMap["OS_Version"] = getOSVersion();
		aMap["Device_Model"] = getDeviceModel();
	}
	return *this;
}
