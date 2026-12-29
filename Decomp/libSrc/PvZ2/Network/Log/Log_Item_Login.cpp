//
//  Log_Item_Login.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LogCollector.h"

/////////////// Logic ///////////////

Log_Item_Login& Log_Item_Login::getBehavior(OUT_PARAM DValue & value)
{
}

Log_Item_Login& Log_Item_Login::getItems(const std::string& result, OUT_PARAM DValue & value)
{
	if (value.isDValueMap())
		value.asDValueMap()["Item"] = result;
	return *this;
}
