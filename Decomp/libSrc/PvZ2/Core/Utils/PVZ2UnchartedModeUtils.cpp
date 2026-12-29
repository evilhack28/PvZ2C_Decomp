//
//  PVZ2UnchartedModeUtils.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "PVZ2UnchartedModeUtils.h"
#include "Board.h"
#include "LawnApp.h"
#include "NameMapper.h"
#include "SeedBank.h"
#include "SeedPacket_Uncharted.h"
#include "gameNetWork/NetworkData.h"

namespace PVZ2UnchartedModeUtils
{

/////////////// Logic ///////////////

std::vector<S2C_DangerRoomPlantNum> GetLevelPlantsAdd()
{
	std::vector<S2C_DangerRoomPlantNum> plants;
	SeedBankNew* seedBank = gLawnApp->m_board->GetSeedBank();
	for (int i = 0; i < seedBank->GetPacketCount(); i++)
	{
		SeedPacket_Uncharted* packet = seedBank->GetPacket(i) ? seedBank->GetPacket(i)->Cast<SeedPacket_Uncharted>() : NULL;
		int plantId = PlantNameMapper::GetInstance().GetIdForName(packet->GetPlantType()->TypeName);
		plants.push_back(S2C_DangerRoomPlantNum(plantId, packet->GetCurNum()));
	}
	return plants;
}

}

void PVZ2UnchartedModeUtils::GoToPVZ2UnchartedModeMainMenu()
{
	gGameStateMgr->ShowWorldMap(GAMETRANSITION_QuickSpiral, GAMETRANSITION_QuickSpiral);
}
