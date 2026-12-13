//
//  Log_Ingame_Behavior.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LogCollector/LogCollector.h"
#include "DNode/DValue.h"
#include "DNode/DString.h"

/////////////// Info ///////////////

Log_Ingame_Behavior& Log_Ingame_Behavior::getBehaviorInfo(const std::string& behaviorID, const std::vector<std::string>& otherParams, OUT_PARAM DValue& value)
{
	DValueMap& aMap = value.asDValueMap();
	aMap["Behavior_ID"] = behaviorID;
	int i = 1;
	for (std::vector<std::string>::const_iterator it = otherParams.begin(), end = otherParams.end(); it != end; ++it, ++i)
	{
		const std::string& aParam = *it;
		DString aKey;
		aKey.format("D%d", i);
		aMap[aKey.c_str()] = aParam;
	}
	for (; i < 5; i++)
	{
		DString aKey;
		aKey.format("D%d", i);
		aMap[aKey.c_str()] = "";
	}
	return *this;
}
