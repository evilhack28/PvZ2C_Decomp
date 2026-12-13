//
//  Log_GameStart_Funnel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LogCollector/LogCollector.h"
#include "DNode/DValue.h"
#include <sys/time.h>

std::unordered_map<std::string, uint64> Log_GameStart_Funnel::s_startTimeMap;

/////////////// Funnel ///////////////

__attribute__((noclone, noinline)) static uint64 GetCurrentTimeMs()
{
	timeval aTime;
	gettimeofday(&aTime, NULL);
	return aTime.tv_sec * 1000 + aTime.tv_usec / 1000;
}

Log_GameStart_Funnel& Log_GameStart_Funnel::funnel(const std::string& behaviorID, OUT_PARAM DValue& value)
{
	getBasicInfo(value);
	DValueMap& aMap = value.asDValueMap();
	aMap["Behavior_ID"] = behaviorID;
	aMap["Duration_Time"] = 0;
	return *this;
}

Log_GameStart_Funnel& Log_GameStart_Funnel::funnelStart(const std::string& behaviorID, OUT_PARAM DValue& value)
{
	getBasicInfo(value);
	DValueMap& aMap = value.asDValueMap();
	aMap["Behavior_ID"] = behaviorID + "_start";
	aMap["Duration_Time"] = 0;
	uint64 aStartTime = GetCurrentTimeMs();
	s_startTimeMap[behaviorID] = aStartTime;
	return *this;
}

Log_GameStart_Funnel& Log_GameStart_Funnel::funnelEnd(const std::string& behaviorID, OUT_PARAM DValue& value)
{
	getBasicInfo(value);
	DValueMap& aMap = value.asDValueMap();
	aMap["Behavior_ID"] = behaviorID + "_end";
	uint64 aEndTime = GetCurrentTimeMs();
	unsigned long long aDuration = aEndTime - s_startTimeMap[behaviorID];
	aMap["Duration_Time"] = aDuration;
	return *this;
}

Log_GameStart_Funnel& Log_GameStart_Funnel::funnelEnd(const std::string& behaviorID, OUT_PARAM DValue& value, bool isSuccess)
{
	getBasicInfo(value);
	DValueMap& aMap = value.asDValueMap();
	if (isSuccess)
		aMap["Behavior_ID"] = behaviorID + "_end_succeed";
	else
		aMap["Behavior_ID"] = behaviorID + "_end_failed";
	uint64 aEndTime = GetCurrentTimeMs();
	unsigned long long aDuration = aEndTime - s_startTimeMap[behaviorID];
	aMap["Duration_Time"] = aDuration;
	return *this;
}
