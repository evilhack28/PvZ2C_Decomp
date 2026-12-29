//
//  GeneralTaskPVPBuyShopObjectListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPVPBuyShopObjectListener);

/////////////// Listener ///////////////

void GeneralTaskPVPBuyShopObjectListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PVPBuyShopObject, Sexy::MakeDelegate(*this, &GeneralTaskPVPBuyShopObjectListener::OnPVPBuyShopObject));
	NeedRemoveListener = true;
}

int GeneralTaskPVPBuyShopObjectListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowPvP();
		return 1;
	}
	return 0;
}

void GeneralTaskPVPBuyShopObjectListener::OnPVPBuyShopObject()
{
	CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskPVPBuyShopObjectListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPVPBuyShopObjectListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPVPBuyShopObjectListener);

}
