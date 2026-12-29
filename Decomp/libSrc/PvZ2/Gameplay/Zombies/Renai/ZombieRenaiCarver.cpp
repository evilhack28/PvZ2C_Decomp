//
//  ZombieRenaiCarver.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieRenaiCarver.h"
#include "ReflectionBuilder.h"

ZombieRenaiCarver::ZombieRenaiCarver()
{
}

RT_CLASS_IMPLEMENT(ZombieRenaiCarver);

RT_CLASS_IMPLEMENT(ZombieRenaiCarverProps);

void ZombieRenaiCarverProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieRenaiCarverProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieRenaiCarverProps);
}

BoardEntity * ZombieRenaiCarver::FindEatTarget()
{
	if (IsSuspended())
		return NULL;
	Rect attackRect = CalcZombieAttackRect();
	return findStatue(CalcRowPosition(), attackRect);
}
