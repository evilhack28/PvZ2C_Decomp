//
//  LuckyChestRequest.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "PlayerInfo.h"
#include "ProfileUtils.h"
#include "DNode/DNodeWidget.h"

class LuckyChestRequest
{
public:
	static void RequestReward();
};

/////////////// Requests ///////////////

void LuckyChestRequest::RequestReward()
{
	int count = ProfileUtils::Profile()->GetMaterialNum("mat_luckychest");
	if (count <= 0)
		return;

	std::map<std::string, std::string> params;
	params["g"] = std::to_string(count);
	DNetwork::getInstance()->requestMsg("V507", params, 30.0f, [count](const std::string& i_response)
	{
	}, true, true, "[NET_CONNECTING]", 0);
}
