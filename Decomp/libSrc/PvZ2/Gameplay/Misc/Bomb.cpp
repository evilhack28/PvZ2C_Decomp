//
//  Bomb.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "Bomb.h"
#include "BombModule.h"

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BombProperties);

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(Bomb);

void Bomb::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Bomb);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardEntity);

		REFLECTION_CLASSBUILDER_FIELD(float, m_whiteFadeToBoardTimeRemaining);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<PopAnimRig>, m_bombPopAnimRig);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Fuse>, m_fuse);
	REFLECTION_CLASSBUILDER_END(Bomb);

	STATEMACHINE_BUILDER_BEGIN(BombState);
		STATEMACHINE_BUILDER_ADDSTATE(INIT, BombState_INIT);
		STATEMACHINE_BUILDER_ADDSTATE(SPAWN, BombState_SPAWN);
		STATEMACHINE_BUILDER_ADDSTATE(READY, BombState_READY);
		STATEMACHINE_BUILDER_ADDSTATE(CLOSETOEXPLOSION, BombState_CLOSETOEXPLOSION);
		STATEMACHINE_BUILDER_ADDSTATE(EXPLODE, BombState_EXPLODE);
	STATEMACHINE_BUILDER_END();
}
