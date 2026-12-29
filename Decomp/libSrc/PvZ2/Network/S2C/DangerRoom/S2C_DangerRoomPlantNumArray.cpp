//
//  S2C_DangerRoomPlantNumArray.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-12.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void S2C_DangerRoomPlantNumArray::ToJason(std::string& js)
{
	SerializeObjToJson(js, "d");
	int pos = js.find('[');
	js.erase(js.begin(), js.begin() + pos);
	js.erase(js.end() - 2, js.end());
}

bool S2C_DangerRoomPlantNumArray::PlantExist(int plantID)
{
	bool found = false;
	for (const S2C_DangerRoomPlantNum& entry : m_plantNumList)
	{
		if (entry.m_plantID == plantID)
		{
			found = true;
			break;
		}
	}

	return found;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_DangerRoomPlantNumArray);

void S2C_DangerRoomPlantNumArray::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_DangerRoomPlantNumArray);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_DangerRoomPlantNum>, m_plantNumList, pl);
	REFLECTION_CLASSBUILDER_END(S2C_DangerRoomPlantNumArray);

}
